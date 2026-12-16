/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "mmu.h"
typedef struct test_tables {
    uint64_t pages[4][NUSANTARA_ARM64_TABLE_ENTRIES];
    uint64_t physical[4];
    unsigned used;
} test_tables_t;
static int table_allocate(void *opaque, nusantara_arm64_page_table_t *table)
{
    test_tables_t *state = (test_tables_t *)opaque;
    unsigned i;
    if (table->physical_address != 0u) {
        for (i = 0u; i < state->used; ++i) {
            if (state->physical[i] == table->physical_address) {
                table->entries = state->pages[i];
                return 1;
            }
        }
        return 0;
    }
    if (state->used >= 4u) return 0;
    table->entries = state->pages[state->used];
    table->physical_address = UINT64_C(0x2000) +
        (uint64_t)state->used * NUSANTARA_ARM64_PAGE_SIZE;
    state->physical[state->used] = table->physical_address;
    ++state->used;
    return 1;
}
int main(void)
{
    nusantara_arm64_mmu_t mmu;
    test_tables_t tables = {0};
    uint64_t root[NUSANTARA_ARM64_TABLE_ENTRIES] = {0};
    assert(nusantara_arm64_mmu_init(&mmu, root, UINT64_C(0x1000),
        table_allocate, &tables) == NUSANTARA_ARM64_MMU_OK);
    assert(nusantara_arm64_mmu_map_framebuffer_device_page(
        &mmu, UINT64_C(0x400000), UINT64_C(0x800000)) ==
        NUSANTARA_ARM64_MMU_OK);
    assert(nusantara_arm64_mmu_unmap_range(
        &mmu, UINT64_C(0x400000), UINT64_C(0x800000), 4096u, 2u) ==
        NUSANTARA_ARM64_MMU_INVALID);
    assert(nusantara_arm64_mmu_lookup_page(&mmu, UINT64_C(0x400000)) != 0u);
    assert(nusantara_arm64_mmu_unmap_range(
        &mmu, UINT64_C(0x400000), UINT64_C(0x800000), 4096u, 1u) ==
        NUSANTARA_ARM64_MMU_OK);
    assert(nusantara_arm64_mmu_lookup_page(&mmu, UINT64_C(0x400000)) == 0u);
    assert(nusantara_arm64_mmu_unmap_range(
        &mmu, UINT64_C(0x400001), UINT64_C(0x800000), 4096u, 1u) ==
        NUSANTARA_ARM64_MMU_INVALID);
    return 0;
}
