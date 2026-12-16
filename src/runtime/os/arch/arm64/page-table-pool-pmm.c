/* SPDX-License-Identifier: Apache-2.0 */
#include "page-table-pool-pmm.h"

static nusantara_arm64_page_table_pool_pmm_status_t
release_run(nusantara_os_physical_frame_allocator_t *pmm,
            uint64_t base, uint64_t page_count)
{
    uint64_t i;
    for (i = 0u; i < page_count; ++i) {
        if (nusantara_os_pmm_free(pmm, base +
                i * NUSANTARA_OS_PAGE_SIZE) != NUSANTARA_OS_PMM_OK)
            return NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_ROLLBACK_ERROR;
    }
    return NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_OK;
}

nusantara_arm64_page_table_pool_pmm_status_t
nusantara_arm64_page_table_pool_pmm_init(
    nusantara_arm64_page_table_pool_t *pool,
    nusantara_arm64_mmu_t *mmu,
    nusantara_os_physical_frame_allocator_t *pmm,
    uint64_t page_count,
    nusantara_arm64_page_table_storage_resolver_t resolve_storage,
    void *resolver_context,
    uint64_t *physical_base_out)
{
    uint64_t base = 0u;
    size_t byte_length;
    void *storage;
    nusantara_arm64_page_table_pool_status_t pool_status;
    nusantara_arm64_page_table_pool_pmm_status_t rollback;
    if (physical_base_out != 0) *physical_base_out = 0u;
    if (pool == 0 || mmu == 0 || pmm == 0 || page_count == 0u ||
        page_count > (uint64_t)(SIZE_MAX / NUSANTARA_OS_PAGE_SIZE) ||
        page_count > UINT64_MAX / NUSANTARA_OS_PAGE_SIZE ||
        resolve_storage == 0 || physical_base_out == 0)
        return NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_INVALID_ARGUMENT;

    if (nusantara_os_pmm_allocate_contiguous(pmm, page_count, &base) !=
        NUSANTARA_OS_PMM_OK)
        return NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_NO_CONTIGUOUS_MEMORY;

    byte_length = (size_t)page_count * NUSANTARA_OS_PAGE_SIZE;
    storage = resolve_storage(resolver_context, base, byte_length);
    if (storage == 0 ||
        ((uintptr_t)storage & (NUSANTARA_OS_PAGE_SIZE - 1u)) != 0u) {
        rollback = release_run(pmm, base, page_count);
        return rollback == NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_OK
            ? NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_NO_WRITABLE_ALIAS : rollback;
    }

    pool_status = nusantara_arm64_page_table_pool_init(
        pool, storage, base, (size_t)page_count);
    if (pool_status == NUSANTARA_ARM64_PAGE_TABLE_POOL_OK)
        pool_status = nusantara_arm64_page_table_pool_init_mmu(pool, mmu);
    if (pool_status != NUSANTARA_ARM64_PAGE_TABLE_POOL_OK) {
        rollback = release_run(pmm, base, page_count);
        pool->initialized = 0;
        pool->storage = 0;
        pool->physical_base = 0u;
        pool->page_capacity = 0u;
        pool->pages_used = 0u;
        return rollback == NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_OK
            ? NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_POOL_ERROR : rollback;
    }
    *physical_base_out = base;
    return NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_OK;
}
