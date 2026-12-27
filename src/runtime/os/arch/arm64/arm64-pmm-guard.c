/* SPDX-License-Identifier: Apache-2.0 */
#include "arm64-pmm-guard.h"

#include <stddef.h>

#if !defined(__aarch64__)
#error "arm64-pmm-guard.c must only be compiled for AArch64"
#endif

#if UINTPTR_MAX != UINT64_MAX
#error "AArch64 PMM guard requires a 64-bit uintptr_t token"
#endif

static int arm64_pmm_guard_acquire(void *context, uintptr_t *token)
{
    nusantara_arm64_pmm_guard_t *guard =
        (nusantara_arm64_pmm_guard_t *)context;
    uint64_t daif;

    if (guard == NULL || token == NULL || guard->initialized == 0u)
        return -1;

    /*
     * Save all DAIF bits, then mask IRQ (I) before contending. This prevents
     * a local IRQ handler from preempting a holder and deadlocking on itself.
     * FIQ/SError handlers are outside the PMM calling contract.
     */
    __asm__ volatile(
        "mrs %0, daif\n\t"
        "msr daifset, #2\n\t"
        "isb"
        : "=r"(daif)
        :
        : "memory");

    while (__atomic_exchange_n(&guard->held, 1u, __ATOMIC_ACQUIRE) != 0u) {
        __asm__ volatile("yield" ::: "memory");
    }

    *token = (uintptr_t)daif;
    return 0;
}

static void arm64_pmm_guard_release(void *context, uintptr_t token)
{
    nusantara_arm64_pmm_guard_t *guard =
        (nusantara_arm64_pmm_guard_t *)context;

    if (guard == NULL || guard->initialized == 0u) {
#if defined(__GNUC__) || defined(__clang__)
        __builtin_trap();
#else
        for (;;) { }
#endif
    }

    __atomic_store_n(&guard->held, 0u, __ATOMIC_RELEASE);

    /* Restore the exact saved DAIF state, not an unconditional IRQ enable. */
    __asm__ volatile(
        "msr daif, %0\n\t"
        "isb"
        :
        : "r"((uint64_t)token)
        : "memory");
}

int nusantara_arm64_pmm_guard_init(
    nusantara_arm64_pmm_guard_t *guard,
    nusantara_os_physical_frame_allocator_t *allocator)
{
    nusantara_os_pmm_status_t status;

    if (guard == NULL || allocator == NULL ||
        guard->initialized != 0u || guard->installed != 0u ||
        __atomic_load_n(&guard->held, __ATOMIC_RELAXED) != 0u)
        return -1;

    guard->held = 0u;
    guard->initialized = 1u;
    status = nusantara_os_pmm_set_guard(
        allocator, guard, arm64_pmm_guard_acquire,
        arm64_pmm_guard_release);
    if (status != NUSANTARA_OS_PMM_OK) {
        guard->initialized = 0u;
        return -1;
    }

    guard->installed = 1u;
    return 0;
}
