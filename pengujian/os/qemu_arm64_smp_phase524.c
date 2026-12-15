/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-boot.h"
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

#define UART0 ((uintptr_t)0x09000000u)
#define UART_FR ((uintptr_t)0x18u)
#define UART_TXFF (1u << 5)
#define SECONDARY_STACK_BYTES 16384u
#define ONLINE_POLL_LIMIT 100000000u
#define MPIDR_AFFINITY_MASK UINT64_C(0x000000ff00ffffff)

static _Alignas(64) nusantara_arm64_secondary_boot_t secondary_boot;
static _Alignas(16) nusantara_arm64_percpu_t secondary_percpu;
static _Alignas(16) uint8_t secondary_stack[SECONDARY_STACK_BYTES];
static int exception_router_storage;
static int irq_scheduler_storage;
static int syscall_service_storage;
static atomic_flag uart_writer = ATOMIC_FLAG_INIT;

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
    uart_puts("NUSANTARA_SMP_ENTRY_REACHED\\r\\n");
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
    return 0;
}
