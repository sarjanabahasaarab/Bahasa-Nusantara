/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-page-table-spinlock.h"

int nus_x86_64_page_table_spinlock_init(
    nus_x86_64_page_table_spinlock *lock,
    void *irq_context,
    nus_x86_64_irq_save_fn irq_save,
    nus_x86_64_irq_restore_fn irq_restore)
{
    if (lock == 0 || irq_save == 0 || irq_restore == 0 ||
        __atomic_load_n(&lock->held, __ATOMIC_RELAXED) != 0u)
        return -1;
    lock->irq_context = irq_context;
    lock->irq_save = irq_save;
    lock->irq_restore = irq_restore;
    return 0;
}

int nus_x86_64_page_table_spinlock_acquire(
    nus_x86_64_page_table_spinlock *lock, uint64_t *flags)
{
    uint64_t saved;
    if (lock == 0 || flags == 0 ||
        lock->irq_save == 0 || lock->irq_restore == 0)
        return -1;

    /* Disable local interrupts before spinning: an interrupt handler on this
     * CPU must never preempt a lock holder and spin on the same lock. */
    saved = lock->irq_save(lock->irq_context);
    while (__atomic_exchange_n(&lock->held, 1u, __ATOMIC_ACQUIRE) != 0u) {
#if defined(__x86_64__) || defined(__i386__)
        __asm__ __volatile__("pause" ::: "memory");
#else
        __asm__ __volatile__("" ::: "memory");
#endif
    }
    *flags = saved;
    return 0;
}

int nus_x86_64_page_table_spinlock_release(
    nus_x86_64_page_table_spinlock *lock, uint64_t flags)
{
    if (lock == 0 || lock->irq_restore == 0 ||
        __atomic_load_n(&lock->held, __ATOMIC_RELAXED) == 0u)
        return -1;
    __atomic_store_n(&lock->held, 0u, __ATOMIC_RELEASE);
    lock->irq_restore(lock->irq_context, flags);
    return 0;
}
