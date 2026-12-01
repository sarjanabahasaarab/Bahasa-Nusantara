/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-window-map.h"
static uint64_t mock_span_length;
static nusantara_arm64_framebuffer_map_status_t mock_map_status;
static size_t mock_mapped_pages;
int nusantara_arm64_fdt_framebuffer_validate(
    const nusantara_arm64_fdt_framebuffer_t *fb, uint64_t page_size,
    nusantara_os_memory_extent_t *reservation)
{
    (void)fb;
    if (page_size != 4096u || reservation == 0 || mock_span_length == 0u)
        return 0;
    reservation->base = UINT64_C(0x800000);
    reservation->length = mock_span_length;
    return 1;
}
nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_map_range_with_kind(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_fdt_framebuffer_t *fb,
    nusantara_arm64_framebuffer_memory_kind_t kind,
    uint64_t va,
    nusantara_arm64_framebuffer_mapping_t *mapping)
{
    (void)mmu; (void)fb;
    assert(kind == NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY);
    assert((va & 4095u) == 0u);
    mapping->virtual_base = va;
    mapping->mapped_length = mock_span_length;
    mapping->mapped_pages = mock_mapped_pages;
    mapping->memory_kind = kind;
    return mock_map_status;
}
int main(void)
{
    nusantara_arm64_framebuffer_window_t window;
    nusantara_arm64_framebuffer_window_entry_t entries[4];
    nusantara_arm64_framebuffer_window_mapping_t result;
    nusantara_arm64_fdt_framebuffer_t fb = {0};
    nusantara_arm64_mmu_t mmu = {0};
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400000), UINT64_C(0x20000), entries, 4u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);

    /* Physical offset + 8192 bytes occupies three pages, not two. */
    mock_span_length = 12288u;
    mock_map_status = NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK;
    mock_mapped_pages = 3u;
    assert(nusantara_arm64_framebuffer_window_map(
        &window, &mmu, &fb, NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY,
        &result) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK);
    assert(result.lease.length == 12288u);
    assert(result.mapping.mapped_length == 12288u);
    assert(result.active == 1 && result.requires_page_table_rebuild == 0);

    /* A failure before any PTE is installed releases its reservation. */
    mock_map_status = NUSANTARA_ARM64_FRAMEBUFFER_MAP_ALREADY_MAPPED;
    mock_mapped_pages = 0u;
    assert(nusantara_arm64_framebuffer_window_map(
        &window, &mmu, &fb, NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY,
        &result) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_MAP_ERROR);
    assert(result.active == 0 && result.lease.length == 0u);

    /* Partial installation retains the VA lease for page-table recovery. */
    mock_map_status = NUSANTARA_ARM64_FRAMEBUFFER_MAP_MMU_FAILURE;
    mock_mapped_pages = 1u;
    assert(nusantara_arm64_framebuffer_window_map(
        &window, &mmu, &fb, NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY,
        &result) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_PARTIAL);
    assert(result.active == 1 && result.requires_page_table_rebuild == 1);
    assert(result.lease.length == 12288u);
    return 0;
}
