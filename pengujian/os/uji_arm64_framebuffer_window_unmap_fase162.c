/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-window-map.h"
static int mock_unmap_ok = 1;
static unsigned calls;
static uint64_t seen_virtual, seen_physical, seen_length;
static unsigned seen_attribute;
int nusantara_arm64_mmu_unmap_range(nusantara_arm64_mmu_t *mmu,
    uint64_t va, uint64_t pa, uint64_t length, unsigned attr)
{
    (void)mmu;
    ++calls; seen_virtual = va; seen_physical = pa;
    seen_length = length; seen_attribute = attr;
    return mock_unmap_ok;
}
static void prepare_mapping(nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_mapping_t *mapping)
{
    assert(nusantara_arm64_framebuffer_window_allocate(
        window, 9000u, &mapping->lease) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    mapping->mapping.virtual_base = mapping->lease.base;
    mapping->mapping.pixel_virtual = mapping->lease.base + 0x123u;
    mapping->mapping.physical_base = UINT64_C(0x800123);
    mapping->mapping.mapped_length = 12288u;
    mapping->mapping.byte_length = 8192u;
    mapping->mapping.mapped_pages = 3u;
    mapping->mapping.memory_kind = NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY;
    mapping->active = 1;
    mapping->requires_page_table_rebuild = 0;
}
int main(void)
{
    nusantara_arm64_framebuffer_window_t window;
    nusantara_arm64_framebuffer_window_entry_t entries[4];
    nusantara_arm64_framebuffer_window_mapping_t mapping = {0};
    nusantara_arm64_mmu_t mmu = {0};
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400000), UINT64_C(0x20000), entries, 4u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    prepare_mapping(&window, &mapping);
    assert(nusantara_arm64_framebuffer_window_unmap(
        &window, &mmu, &mapping) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK);
    assert(calls == 1u && seen_virtual == UINT64_C(0x400000));
    assert(seen_physical == UINT64_C(0x800000) && seen_length == 12288u);
    assert(seen_attribute == 1u && mapping.lease.length == 0u);
    assert(mapping.active == 0);
    prepare_mapping(&window, &mapping);
    mock_unmap_ok = 0;
    assert(nusantara_arm64_framebuffer_window_unmap(
        &window, &mmu, &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_UNMAP_ERROR);
    assert(mapping.active == 1 && mapping.lease.length == 12288u);
    mapping.requires_page_table_rebuild = 1;
    assert(nusantara_arm64_framebuffer_window_unmap(
        &window, &mmu, &mapping) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_RECOVERY_REQUIRED);
    assert(nusantara_arm64_framebuffer_window_release_after_rebuild(
        &window, &mapping) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK);
    assert(mapping.lease.length == 0u && mapping.active == 0);
    return 0;
}
