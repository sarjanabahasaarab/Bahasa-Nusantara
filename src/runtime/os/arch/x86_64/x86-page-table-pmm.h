/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_PAGE_TABLE_PMM_H
#define NUSANTARA_X86_64_PAGE_TABLE_PMM_H

#include "x86-page-table.h"
#include "../../memory/physical-frame-allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*nus_x86_64_pt_resolve_table_fn)(
    void *context, uint64_t physical_address, uint64_t **entries);
typedef void (*nus_x86_64_pt_invalidate_fn)(
    void *context, uint64_t virtual_address);

/* Resolver must return a writable kernel alias for one complete 4 KiB frame.
 * The invalidation callback must complete local INVLPG and remote shootdown.
 * Caller serializes all page-table mutations and PMM access.
 *
 * Zero-initialize this backend before its first init call. Reinitialization is
 * rejected while pending_release_frame is nonzero, so a failed PMM rollback
 * cannot be forgotten by resetting the backend. */
typedef struct nus_x86_64_page_table_pmm {
    nusantara_os_physical_frame_allocator_t *pmm;
    nus_x86_64_pt_resolve_table_fn resolve;
    void *resolve_context;
    nus_x86_64_pt_invalidate_fn invalidate;
    void *invalidate_context;
    /* A failed rollback is retained here and retried before another allocation. */
    uint64_t pending_release_frame;
} nus_x86_64_page_table_pmm;

int nus_x86_64_page_table_pmm_init(
    nus_x86_64_page_table_pmm *backend,
    nusantara_os_physical_frame_allocator_t *pmm,
    nus_x86_64_pt_resolve_table_fn resolve,
    void *resolve_context,
    nus_x86_64_pt_invalidate_fn invalidate,
    void *invalidate_context,
    nus_x86_64_page_table_ops *ops);

#ifdef __cplusplus
}
#endif
#endif
