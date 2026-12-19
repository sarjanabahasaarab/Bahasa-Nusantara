/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_PAGE_TABLE_SPINLOCK_H
#define NUSANTARA_X86_64_PAGE_TABLE_SPINLOCK_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t (*nus_x86_64_irq_save_fn)(void *context);
typedef void (*nus_x86_64_irq_restore_fn)(void *context, uint64_t flags);

typedef struct nus_x86_64_page_table_spinlock {
    uint32_t held;
    void *irq_context;
    nus_x86_64_irq_save_fn irq_save;
    nus_x86_64_irq_restore_fn irq_restore;
} nus_x86_64_page_table_spinlock;

/* Initialize with architecture IRQ save/disable and restore callbacks.
 * The object must be zero-initialized before its first initialization. */
int nus_x86_64_page_table_spinlock_init(
    nus_x86_64_page_table_spinlock *lock,
    void *irq_context,
    nus_x86_64_irq_save_fn irq_save,
    nus_x86_64_irq_restore_fn irq_restore);

/* flags is caller-owned (normally a stack local), never shared in the lock. */
int nus_x86_64_page_table_spinlock_acquire(
    nus_x86_64_page_table_spinlock *lock, uint64_t *flags);
int nus_x86_64_page_table_spinlock_release(
    nus_x86_64_page_table_spinlock *lock, uint64_t flags);

#ifdef __cplusplus
}
#endif
#endif
