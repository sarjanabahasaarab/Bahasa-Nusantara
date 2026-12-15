/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-window-map.h"
#include "framebuffer-reservation.h"
nusantara_arm64_framebuffer_window_map_status_t
nusantara_arm64_framebuffer_window_map(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_arm64_framebuffer_memory_kind_t memory_kind,
    nusantara_arm64_framebuffer_window_mapping_t *result)
{
    nusantara_os_memory_extent_t span;
    nusantara_arm64_framebuffer_window_status_t window_status;
    nusantara_arm64_framebuffer_map_status_t map_status;
    if (result != 0) {
        result->lease.base = 0u;
        result->lease.length = 0u;
        result->lease.generation = 0u;
        result->lease.slot = SIZE_MAX;
        result->mapping.virtual_base = 0u;
        result->mapping.pixel_virtual = 0u;
        result->mapping.physical_base = 0u;
        result->mapping.mapped_length = 0u;
        result->mapping.byte_length = 0u;
        result->mapping.mapped_pages = 0u;
        result->mapping.memory_kind = 0;
        result->active = 0;
        result->requires_page_table_rebuild = 0;
    }
    if (window == 0 || mmu == 0 || framebuffer == 0 || result == 0)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_INVALID_ARGUMENT;
    if (!nusantara_arm64_fdt_framebuffer_validate(
            framebuffer, NUSANTARA_ARM64_PAGE_SIZE, &span) ||
        span.length == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_INVALID_ARGUMENT;
    window_status = nusantara_arm64_framebuffer_window_allocate(
        window, span.length, &result->lease);
    if (window_status != NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_WINDOW_ERROR;
    map_status = nusantara_arm64_framebuffer_map_range_with_kind(
        mmu, framebuffer, memory_kind, result->lease.base, &result->mapping);
    if (map_status == NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK) {
        result->active = 1;
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK;
    }
    if (result->mapping.mapped_pages != 0u) {
        result->active = 1;
        result->requires_page_table_rebuild = 1;
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_PARTIAL;
    }
    if (nusantara_arm64_framebuffer_window_release(
            window, &result->lease) != NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_WINDOW_ERROR;
    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_MAP_ERROR;
}
