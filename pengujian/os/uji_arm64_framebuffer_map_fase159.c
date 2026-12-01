/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <string.h>
#include "framebuffer-map.h"
#include "mmu-control.h"
static alignas(4096) uint64_t root[512];
static alignas(4096) uint64_t tables[3][512];
static unsigned next_table;
static int allocate_table(void *context, nusantara_arm64_page_table_t *table)
{
    unsigned i;
    (void)context;
    if (table == 0) return 0;
    if (table->physical_address != 0u) {
        for (i = 0u; i < 3u; ++i) {
            if (table->physical_address == UINT64_C(0x101000) +
                    (uint64_t)i * NUSANTARA_ARM64_PAGE_SIZE) {
                table->entries = tables[i];
                return 1;
            }
        }
        return 0;
    }
    if (next_table >= 3u) return 0;
    table->entries = tables[next_table];
    table->physical_address = UINT64_C(0x101000) +
        (uint64_t)next_table * NUSANTARA_ARM64_PAGE_SIZE;
    ++next_table;
    return 1;
}
int main(void)
{
    nusantara_arm64_mmu_t mmu;
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x800123), UINT64_C(8192), 16u, 2u, 64u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_arm64_framebuffer_mapping_t mapping;
    uint64_t descriptor;
    assert(nusantara_arm64_mmu_mair_value() == UINT64_C(0x004404ff));
    memset(root, 0, sizeof(root));
    memset(tables, 0, sizeof(tables));
    next_table = 0u;
    assert(nusantara_arm64_mmu_init(&mmu, root, UINT64_C(0x100000),
                                    allocate_table, 0));
    assert(nusantara_arm64_framebuffer_map_range(
        &mmu, &fb, UINT64_C(0x400000), &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK);
    assert(mapping.virtual_base == UINT64_C(0x400000));
    assert(mapping.pixel_virtual == UINT64_C(0x400123));
    assert(mapping.physical_base == fb.physical_base);
    assert(mapping.mapped_length == UINT64_C(12288));
    assert(mapping.byte_length == fb.byte_length);
    assert(mapping.mapped_pages == 3u);
    assert(mapping.memory_kind == NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED);
    descriptor = nusantara_arm64_mmu_lookup_page(&mmu, UINT64_C(0x400000));
    assert((descriptor & NUSANTARA_ARM64_PA_MASK) == UINT64_C(0x800000));
    assert(((descriptor >> 2) & 7u) == 2u);
    assert((descriptor & NUSANTARA_ARM64_DESC_PXN) != 0u);
    assert((descriptor & NUSANTARA_ARM64_DESC_UXN) != 0u);
    descriptor = nusantara_arm64_mmu_lookup_page(&mmu, UINT64_C(0x402000));
    assert((descriptor & NUSANTARA_ARM64_PA_MASK) == UINT64_C(0x802000));
    assert(nusantara_arm64_framebuffer_map_range_with_kind(
        &mmu, &fb, NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY,
        UINT64_C(0x404000), &mapping) == NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK);
    assert(mapping.memory_kind == NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY);
    assert(mapping.mapped_pages == 3u);
    descriptor = nusantara_arm64_mmu_lookup_page(&mmu, UINT64_C(0x404000));
    assert((descriptor & NUSANTARA_ARM64_PA_MASK) == UINT64_C(0x800000));
    assert(((descriptor >> 2) & 7u) == 1u);
    assert((descriptor & NUSANTARA_ARM64_DESC_PXN) != 0u);
    assert((descriptor & NUSANTARA_ARM64_DESC_UXN) != 0u);
    assert(nusantara_arm64_framebuffer_map_range(
        &mmu, &fb, UINT64_C(0x400000), &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_MAP_ALREADY_MAPPED);
    assert(mapping.mapped_pages == 0u);
    assert(nusantara_arm64_framebuffer_map_range_with_kind(
        &mmu, &fb, (nusantara_arm64_framebuffer_memory_kind_t)99,
        UINT64_C(0x408000), &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_MAP_INVALID_ARGUMENT);
    assert(nusantara_arm64_framebuffer_map_range(
        &mmu, &fb, UINT64_C(0x400001), &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_MAP_INVALID_ARGUMENT);
    assert(nusantara_arm64_framebuffer_map_range(
        &mmu, &fb, UINT64_C(0x0000fffffffff000), &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW);
    fb.byte_length = UINT64_MAX;
    assert(nusantara_arm64_framebuffer_map_range(
        &mmu, &fb, UINT64_C(0x500000), &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW);
    return 0;
}
