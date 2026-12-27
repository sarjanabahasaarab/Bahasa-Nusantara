/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-boot.h"
#include "arm64-pmm-guard.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdatomic.h>

#define UART0 ((uintptr_t)0x09000000u)
#define UART_FR ((uintptr_t)0x18u)
#define UART_TXFF (1u << 5)
#define SECONDARY_STACK_BYTES 16384u
#define ONLINE_POLL_LIMIT 100000000u
#define MPIDR_AFFINITY_MASK UINT64_C(0x000000ff00ffffff)
#define PMM_TEST_FRAMES 128u
#define PMM_TEST_EXTENT_FRAMES 1024u

static _Alignas(64) nusantara_arm64_secondary_boot_t secondary_boot;
static _Alignas(16) nusantara_arm64_percpu_t secondary_percpu;
static _Alignas(16) uint8_t secondary_stack[SECONDARY_STACK_BYTES];
static int exception_router_storage;
static int irq_scheduler_storage;
static int syscall_service_storage;
static atomic_flag uart_writer = ATOMIC_FLAG_INIT;
static nusantara_os_physical_frame_allocator_t test_pmm;
static nusantara_arm64_pmm_guard_t test_pmm_guard;
static nusantara_os_memory_extent_t test_extent = {
    UINT64_C(0x40000000),
    (uint64_t)PMM_TEST_EXTENT_FRAMES * NUSANTARA_OS_PAGE_SIZE
};
static uint8_t test_state_map[PMM_TEST_EXTENT_FRAMES / 4u];
static uint64_t primary_frames[PMM_TEST_FRAMES];
static uint64_t secondary_frames[PMM_TEST_FRAMES];
static atomic_int secondary_pmm_status = ATOMIC_VAR_INIT(-1);
static atomic_bool secondary_pmm_done = ATOMIC_VAR_INIT(false);
static atomic_bool secondary_pmm_ready = ATOMIC_VAR_INIT(false);
static atomic_bool pmm_contention_start = ATOMIC_VAR_INIT(false);

static void uart_puts(const char *message);

static int allocate_test_batch(uint64_t *frames)
{
    for (size_t i = 0u; i < PMM_TEST_FRAMES; ++i) {
        if (nusantara_os_pmm_allocate(&test_pmm, &frames[i]) != NUSANTARA_OS_PMM_OK)
            return -1;
    }
    return 0;
}

static int verify_disjoint_batches(void)
{
    for (size_t i = 0u; i < PMM_TEST_FRAMES; ++i)
        for (size_t j = 0u; j < PMM_TEST_FRAMES; ++j)
            if (primary_frames[i] == secondary_frames[j]) return -1;
    return 0;
}

#if defined(NUSANTARA_ARM64_SMP_PMM_DIAGNOSTIC)
void nusantara_phase669_secondary_pmm_test(void)
{
    int status;
    atomic_store_explicit(&secondary_pmm_ready, true, memory_order_release);
    while (!atomic_load_explicit(&pmm_contention_start, memory_order_acquire))
        __asm__ volatile("yield" ::: "memory");
    status = allocate_test_batch(secondary_frames);
    atomic_store_explicit(&secondary_pmm_status, status, memory_order_release);
    atomic_store_explicit(&secondary_pmm_done, true, memory_order_release);
    uart_puts(status == 0
        ? "NUSANTARA_ARM64_SMP_SECONDARY_PMM_BATCH_OK\r\n"
        : "NUSANTARA_ARM64_SMP_SECONDARY_PMM_BATCH_FAIL\r\n");
}
#endif

static void uart_lock(void)
{
    while (atomic_flag_test_and_set_explicit(&uart_writer, memory_order_acquire)) { }
}

static void uart_unlock(void)
{
    atomic_flag_clear_explicit(&uart_writer, memory_order_release);
}

static void uart_putc(char value)
{
    volatile uint32_t *flags = (volatile uint32_t *)(UART0 + UART_FR);
    volatile uint32_t *data = (volatile uint32_t *)UART0;
    while ((*flags & UART_TXFF) != 0u) { }
    *data = (uint32_t)(uint8_t)value;
}

static void uart_puts(const char *message)
{
    uart_lock();
    while (*message != '\0')
        uart_putc(*message++);
    uart_unlock();
}

static void uart_puthex(uint64_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    uart_lock();
    for (int shift = 60; shift >= 0; shift -= 4)
        uart_putc(digits[(value >> (unsigned)shift) & 0x0fu]);
    uart_unlock();
}

#if defined(NUSANTARA_ARM64_SMP_ENTRY_DIAGNOSTIC)
void nusantara_phase524_secondary_entry_reached(void)
{
    uart_puts("NUSANTARA_SMP_ENTRY_REACHED\r\n");
}
#endif

static int publish_descriptor(
    void *context, const nusantara_arm64_secondary_boot_t *boot)
{
    uintptr_t start = (uintptr_t)boot;
    uintptr_t end = start + sizeof(*boot);
    uintptr_t line;
    (void)context;
    for (line = start & ~(uintptr_t)63u; line < end; line += 64u)
        __asm__ volatile("dc cvac, %0" :: "r"(line) : "memory");
    __asm__ volatile("dsb sy" ::: "memory");
    return 1;
}

int nusantara_phase524_main(void)
{
    int64_t psci_result = INT64_MIN;
    nusantara_arm64_secondary_start_status_t start_status;
    /* This API returns the wait_online enum, not the combined start/wait enum. */
    nusantara_arm64_secondary_wait_status_t wait_status;
    const uintptr_t stack_top =
        (uintptr_t)secondary_stack + sizeof(secondary_stack);
    const uint64_t target_mpidr = UINT64_C(1);

    uint64_t primary_mpidr;
    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(primary_mpidr));
    uart_puts("NUSANTARA_ARM64_SMP_PRIMARY_ONLINE\r\n");
    uart_puts("NUSANTARA_ARM64_SMP_PRIMARY_MPIDR=0x");
    uart_puthex(primary_mpidr);
    uart_puts("\r\n");
    uart_puts("NUSANTARA_ARM64_SMP_STAGE=PERCPU_SETUP\r\n");
    if ((primary_mpidr & MPIDR_AFFINITY_MASK) ==
        (target_mpidr & MPIDR_AFFINITY_MASK)) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: TARGET_IS_PRIMARY\r\n");
        return 5;
    }

    if (nusantara_os_pmm_init(&test_pmm, &test_extent, 1u,
            test_state_map, sizeof(test_state_map)) != NUSANTARA_OS_PMM_OK ||
        nusantara_arm64_pmm_guard_init(&test_pmm_guard, &test_pmm) != 0) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: PMM_GUARD_SETUP\r\n");
        return 6;
    }
    uart_puts("NUSANTARA_ARM64_SMP_PMM_GUARD_INSTALLED\r\n");

    if (nusantara_arm64_percpu_prepare(&secondary_percpu, 1u) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(
            &secondary_percpu, &exception_router_storage,
            &irq_scheduler_storage, &syscall_service_storage, stack_top) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&secondary_percpu) !=
            NUSANTARA_ARM64_PERCPU_OK) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: PERCPU_SETUP\r\n");
        return 1;
    }

    if (nusantara_arm64_secondary_prepare(
            &secondary_boot, 1u, target_mpidr, stack_top, &secondary_percpu) !=
        NUSANTARA_ARM64_SECONDARY_PREPARED) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: DESCRIPTOR_SETUP\r\n");
        return 2;
    }

    uart_puts("NUSANTARA_ARM64_SMP_STAGE=DESCRIPTOR_READY\r\n");
    uart_puts("NUSANTARA_ARM64_SMP_TARGET_MPIDR=0x");
    uart_puthex(target_mpidr);
    uart_puts("\r\n");
    uart_puts("NUSANTARA_ARM64_SMP_STAGE=BEFORE_PSCI_CPU_ON\r\n");
    start_status = nusantara_arm64_secondary_start(
        &secondary_boot, (uintptr_t)&secondary_boot,
        (uintptr_t)&nusantara_arm64_secondary_entry,
        NUSANTARA_ARM64_PSCI_CONDUIT_SMC, publish_descriptor, 0,
        &psci_result);
    uart_puts("NUSANTARA_ARM64_SMP_STAGE=AFTER_PSCI_CPU_ON result=0x");
    uart_puthex((uint64_t)psci_result);
    uart_puts(" status=0x");
    uart_puthex((uint64_t)start_status);
    uart_puts("\r\n");
    if (start_status != NUSANTARA_ARM64_SECONDARY_START_OK ||
        psci_result != 0) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: PSCI_CPU_ON\r\n");
        return 3;
    }

    wait_status = nusantara_arm64_secondary_wait_online(
        &secondary_boot, ONLINE_POLL_LIMIT);
    uart_puts("NUSANTARA_ARM64_SMP_STAGE=WAIT_RESULT status=0x");
    uart_puthex((uint64_t)wait_status);
    uart_puts("\r\n");
    if (wait_status != NUSANTARA_ARM64_SECONDARY_WAIT_ONLINE) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: SECONDARY_NOT_ONLINE\r\n");
        return 4;
    }

    uart_puts("NUSANTARA_ARM64_SMP_SECONDARY_ONLINE\r\n");
    uart_puts("NUSANTARA_ARM64_SMP_TWO_CPUS_ONLINE\r\n");
    uart_puts("NUSANTARA_ARM64_SMP_PMM_CONTENTION_BEGIN\r\n");
    while (!atomic_load_explicit(&secondary_pmm_ready, memory_order_acquire))
        __asm__ volatile("yield" ::: "memory");
    uart_puts("NUSANTARA_ARM64_SMP_PMM_CONTENTION_BARRIER_READY\r\n");
    atomic_store_explicit(&pmm_contention_start, true, memory_order_release);
    uart_puts("NUSANTARA_ARM64_SMP_PMM_CONTENTION_BARRIER_RELEASED\r\n");
    if (allocate_test_batch(primary_frames) != 0) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: PRIMARY_PMM_BATCH\r\n");
        return 7;
    }
    while (!atomic_load_explicit(&secondary_pmm_done, memory_order_acquire))
        __asm__ volatile("yield" ::: "memory");
    if (atomic_load_explicit(&secondary_pmm_status, memory_order_acquire) != 0 ||
        verify_disjoint_batches() != 0) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: PMM_BATCH_OVERLAP\r\n");
        return 8;
    }
    for (size_t i = 0u; i < PMM_TEST_FRAMES; ++i) {
        if (nusantara_os_pmm_free(&test_pmm, primary_frames[i]) != NUSANTARA_OS_PMM_OK ||
            nusantara_os_pmm_free(&test_pmm, secondary_frames[i]) != NUSANTARA_OS_PMM_OK) {
            uart_puts("NUSANTARA_ARM64_SMP_FAIL: PMM_BATCH_FREE\r\n");
            return 9;
        }
    }
    if (nusantara_os_pmm_free_frames(&test_pmm) != nusantara_os_pmm_total_frames(&test_pmm)) {
        uart_puts("NUSANTARA_ARM64_SMP_FAIL: PMM_ACCOUNTING\r\n");
        return 10;
    }
    uart_puts("NUSANTARA_ARM64_SMP_PMM_CONTENTION_PASSED\r\n");
    return 0;
}
