/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "page-table-pool-pmm.h"

_Alignas(4096) static uint8_t storage[8u * 4096u];
/* The PMM stores two state bits per frame: 64 frames require 16 bytes. */
static uint8_t bitmap[(64u * 2u + 7u) / 8u];
static nusantara_os_memory_extent_t extents[] = {
    { UINT64_C(0x42000000), (UINT64_C(64) * UINT64_C(4096)) }
};
static void *resolve(void *context, uint64_t base, size_t length)
{
    (void)context;
    if (base != UINT64_C(0x42002000) || length != sizeof(storage))
        return 0;
    return storage;
}
static void *reject_alias(void *context, uint64_t base, size_t length)
{
    (void)context; (void)base; (void)length;
    return 0;
}
int main(void)
{
    nusantara_os_physical_frame_allocator_t pmm;
    nusantara_arm64_page_table_pool_t pool;
    nusantara_arm64_mmu_t mmu;
    uint64_t base = 0u;
    assert(nusantara_os_pmm_init(&pmm, extents, 1u, bitmap,
        sizeof(bitmap)) == NUSANTARA_OS_PMM_OK);
    assert(nusantara_os_pmm_reserve(&pmm, UINT64_C(0x42000000),
        (UINT64_C(2) * UINT64_C(4096))) == NUSANTARA_OS_PMM_OK);

    assert(nusantara_arm64_page_table_pool_pmm_init(&pool, &mmu, &pmm,
        8u, resolve, 0, &base) == NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_OK);
    assert(base == UINT64_C(0x42002000));
    assert(pool.pages_used == 1u);
    assert(nusantara_os_pmm_free_frames(&pmm) == 54u);

    /* A failed physical-to-virtual resolver must roll back every frame. */
    assert(nusantara_arm64_page_table_pool_pmm_init(&pool, &mmu, &pmm,
        4u, reject_alias, 0, &base) ==
        NUSANTARA_ARM64_PAGE_TABLE_POOL_PMM_NO_WRITABLE_ALIAS);
    assert(base == 0u);
    assert(nusantara_os_pmm_free_frames(&pmm) == 54u);
    /* The successful page-table pool still owns its first frame. Verify
     * allocation skips it instead of freeing a frame that backs page tables. */
    {
        uint64_t probe = 0u;
        assert(nusantara_os_pmm_allocate(&pmm, &probe) == NUSANTARA_OS_PMM_OK);
        assert(probe != UINT64_C(0x42002000));
        assert(nusantara_os_pmm_free(&pmm, probe) == NUSANTARA_OS_PMM_OK);
        assert(nusantara_os_pmm_free_frames(&pmm) == 54u);
    }
    return 0;
}
