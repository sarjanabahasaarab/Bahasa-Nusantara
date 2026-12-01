/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <string.h>
#include "mmu.h"

static alignas(4096) uint64_t root[512];
static alignas(4096) uint64_t tables[3][512];
static unsigned next_table;

static int table_allocator(void *context, nusantara_arm64_page_table_t *table)
{
    unsigned i;
    (void)context;
    if (table == 0) return 0;
    if (table->physical_address != 0u) {
        for (i = 0u; i < 3u; ++i) {
            if (table->physical_address == UINT64_C(0x101000) + (uint64_t)i * 4096u) {
                table->entries = tables[i];
                return 1;
            }
        }
        return 0;
    }
    if (next_table >= 3u) return 0;
    table->entries = tables[next_table];
    table->physical_address = UINT64_C(0x101000) + (uint64_t)next_table * 4096u;
    ++next_table;
    return 1;
}

int main(void)
{
    nusantara_arm64_mmu_t mmu;
    uint64_t descriptor;
    memset(root, 0, sizeof(root));
    memset(tables, 0, sizeof(tables));
    next_table = 0u;
    assert(nusantara_arm64_mmu_init(&mmu, root, UINT64_C(0x100000),
                                    table_allocator, 0));
    assert(nusantara_arm64_mmu_map_framebuffer_page(
        &mmu, UINT64_C(0x400000), UINT64_C(0x800000)));
    descriptor = nusantara_arm64_mmu_lookup_page(&mmu, UINT64_C(0x400000));
    assert((descriptor & NUSANTARA_ARM64_PA_MASK) == UINT64_C(0x800000));
    assert(((descriptor >> 2) & 7u) == 2u); /* MAIR AttrIdx 2: Normal NC */
    assert((descriptor & (UINT64_C(3) << 6)) == 0u); /* privileged RW */
    assert((descriptor & NUSANTARA_ARM64_DESC_PXN) != 0u);
    assert((descriptor & NUSANTARA_ARM64_DESC_UXN) != 0u); /* both ELs cannot execute */
    assert((descriptor & NUSANTARA_ARM64_DESC_AF) != 0u);
    assert(!nusantara_arm64_mmu_map_framebuffer_page(
        &mmu, UINT64_C(0x400000), UINT64_C(0x801000))); /* no overwrite */
    assert(!nusantara_arm64_mmu_map_framebuffer_page(
        &mmu, UINT64_C(0x400001), UINT64_C(0x801000))); /* alignment */
    assert(!nusantara_arm64_mmu_map_framebuffer_page(
        &mmu, UINT64_C(0x401000), UINT64_C(0x100000000000))); /* PA width */
    assert(nusantara_arm64_mmu_map_page(
        &mmu, UINT64_C(0x401000), UINT64_C(0x801000),
        NUSANTARA_ARM64_PAGE_KERNEL_RW, 0));
    descriptor = nusantara_arm64_mmu_lookup_page(&mmu, UINT64_C(0x401000));
    assert(((descriptor >> 2) & 7u) == 0u); /* ordinary WBWA mapping unchanged */
    return 0;
}
