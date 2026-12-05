/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_H
#define NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_H
#include <stddef.h>
#include <stdint.h>
#include "page-table-pool.h"
#include "../../memory/physical-frame-allocator.h"

typedef void *(*nusantara_arm64_page_table_storage_resolver_t)(
    void *context, uint64_t physical_base, size_t byte_length);

typedef enum nusantara_arm64_page_table_pool_pmm_status {
    NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_OK = 0,
    NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_INVALID_ARGUMENT,
    NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_NO_CONTIGUOUS_MEMORY,
    NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_NO_WRITABLE_ALIAS,
    NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_POOL_ERROR,
    NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_ROLLBACK_ERROR
} nusantara_arm64_page_table_pool_pmm_status_t;

/* Allocates and owns a contiguous PMM run. The resolver must return a writable
 * virtual alias for the entire physical range; physical addresses are never
 * cast to pointers. On setup failure, all allocated frames are returned. */
nusantara_arm64_page_table_pool_pmm_status_t
nusantara_arm64_page_table_pool_pmm_init(
    nusantara_arm64_page_table_pool_t *pool,
    nusantara_arm64_mmu_t *mmu,
    nusantara_os_physical_frame_allocator_t *pmm,
    uint64_t page_count,
    nusantara_arm64_page_table_storage_resolver_t resolve_storage,
    void *resolver_context,
    uint64_t *physical_base_out);
#endif
