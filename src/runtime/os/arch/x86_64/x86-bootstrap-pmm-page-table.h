/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_BOOTSTRAP_PMM_PAGE_TABLE_H
#define NUSANTARA_X86_64_BOOTSTRAP_PMM_PAGE_TABLE_H

#include "x86-page-table.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Adapter for the Phase 89/90 bootstrap allocator ABI:
 *   allocate(): RAX = physical frame, zero on exhaustion
 *   release(frame): RAX = 1 on success, zero on failure
 *
 * The bootstrap allocator currently manages only its verified low-memory
 * window and is single-CPU. The caller must keep this adapter BSP-only and
 * serialize page-table mutations until an SMP-safe allocator is available.
 * invalidate_page_sync is synchronous only for this single active BSP; it
 * must not be used after APs can execute in the affected address space.
 */
typedef uint64_t (*nus_x86_64_bootstrap_pmm_allocate_fn)(void);
typedef uint64_t (*nus_x86_64_bootstrap_pmm_release_fn)(uint64_t frame);
typedef int (*nus_x86_64_bootstrap_pmm_resolve_fn)(
    void *context, uint64_t physical, uint64_t **entries);
typedef void (*nus_x86_64_bootstrap_pmm_invalidate_fn)(
    void *context, uint64_t virtual_address);

typedef struct nus_x86_64_bootstrap_pmm_page_table {
    nus_x86_64_bootstrap_pmm_allocate_fn allocate;
    nus_x86_64_bootstrap_pmm_release_fn release;
    nus_x86_64_bootstrap_pmm_resolve_fn resolve;
    void *resolve_context;
    nus_x86_64_bootstrap_pmm_invalidate_fn invalidate;
    void *invalidate_context;
    /* Retains ownership when a failed allocation cannot be rolled back. */
    uint64_t pending_release_frame;
} nus_x86_64_bootstrap_pmm_page_table;

/* Zero-initialize backend before first use. Reinit is rejected while a
 * rollback frame is pending. resolve must return a writable 4 KiB alias. */
int nus_x86_64_bootstrap_pmm_page_table_init(
    nus_x86_64_bootstrap_pmm_page_table *backend,
    nus_x86_64_bootstrap_pmm_allocate_fn allocate,
    nus_x86_64_bootstrap_pmm_release_fn release,
    nus_x86_64_bootstrap_pmm_resolve_fn resolve,
    void *resolve_context,
    nus_x86_64_bootstrap_pmm_invalidate_fn invalidate,
    void *invalidate_context,
    nus_x86_64_page_table_ops *ops);

#ifdef __cplusplus
}
#endif
#endif
