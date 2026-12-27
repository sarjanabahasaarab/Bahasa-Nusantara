/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-pmm-guard.h"

#include <stddef.h>

#if UINTPTR_MAX < UINT64_MAX
#error "x86_64 PMM guard requires uintptr_t to hold saved 64-bit IRQ flags"
#endif

static int pmm_guard_acquire(void *context, uintptr_t *token)
{
    nus_x86_64_pmm_guard_t *guard = (nus_x86_64_pmm_guard_t *)context;
    uint64_t flags = 0u;

    if (guard == NULL || token == NULL || guard->initialized == 0u)
        return -1;
    if (nus_x86_64_page_table_spinlock_acquire(&guard->lock, &flags) != 0)
        return -1;

    *token = (uintptr_t)flags;
    return 0;
}

static void pmm_guard_release(void *context, uintptr_t token)
{
    nus_x86_64_pmm_guard_t *guard = (nus_x86_64_pmm_guard_t *)context;

    if (guard == NULL || guard->initialized == 0u)
        return;

    /*
     * The PMM callback ABI has no error return. A failed unlock indicates
     * corrupted lock ownership and cannot be recovered safely; trap rather
     * than silently leaving interrupts disabled or exposing a held lock.
     */
    if (nus_x86_64_page_table_spinlock_release(
            &guard->lock, (uint64_t)token) != 0) {
#if defined(__GNUC__) || defined(__clang__)
        __builtin_trap();
#else
        for (;;) { }
#endif
    }
}

int nus_x86_64_pmm_guard_init(
    nus_x86_64_pmm_guard_t *guard,
    nusantara_os_physical_frame_allocator_t *allocator,
    void *irq_context,
    nus_x86_64_irq_save_fn irq_save,
    nus_x86_64_irq_restore_fn irq_restore)
{
    nusantara_os_pmm_status_t status;

    if (guard == NULL || allocator == NULL ||
        irq_save == NULL || irq_restore == NULL ||
        guard->initialized != 0u || guard->installed != 0u)
        return -1;

    if (nus_x86_64_page_table_spinlock_init(
            &guard->lock, irq_context, irq_save, irq_restore) != 0)
        return -1;

    guard->initialized = 1u;
    status = nusantara_os_pmm_set_guard(
        allocator, guard, pmm_guard_acquire, pmm_guard_release);
    if (status != NUSANTARA_OS_PMM_OK) {
        guard->initialized = 0u;
        return -1;
    }

    guard->installed = 1u;
    return 0;
}
