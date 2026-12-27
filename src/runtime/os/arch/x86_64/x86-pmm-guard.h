/* SPDX-License-Identifier: Apache-2.0
 * NUSANTARA OS — x86_64 physical-memory-manager guard adapter.
 */
#ifndef NUSANTARA_X86_64_PMM_GUARD_H
#define NUSANTARA_X86_64_PMM_GUARD_H

#include <stdint.h>
#include "../../memory/physical-frame-allocator.h"
#include "x86-page-table-spinlock.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_x86_64_pmm_guard {
    nus_x86_64_page_table_spinlock lock;
    uint8_t initialized;
    uint8_t installed;
} nus_x86_64_pmm_guard_t;

/*
 * The guard object must be zero-initialized and initialized on the bootstrap
 * processor while the PMM is quiescent. irq_save must save the caller's exact
 * interrupt state and disable local interrupts; irq_restore restores that
 * exact state. The adapter owns a dedicated lock, avoiding lock-order
 * coupling with the page-table lock.
 */
int nus_x86_64_pmm_guard_init(
    nus_x86_64_pmm_guard_t *guard,
    nusantara_os_physical_frame_allocator_t *allocator,
    void *irq_context,
    nus_x86_64_irq_save_fn irq_save,
    nus_x86_64_irq_restore_fn irq_restore);

#ifdef __cplusplus
}
#endif
#endif
