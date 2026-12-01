/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-map.h"
#include "framebuffer-reservation.h"

nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_map_range(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    uint64_t virtual_base,
    nusantara_arm64_framebuffer_mapping_t *mapping)
{
    nusantara_os_memory_extent_t span;
    uint64_t virtual_end, physical_end, offset, page_count, i;
    if (mapping != 0) {
        mapping->virtual_base = 0u;
        mapping->pixel_virtual = 0u;
        mapping->physical_base = 0u;
        mapping->mapped_length = 0u;
        mapping->byte_length = 0u;
        mapping->mapped_pages = 0u;
    }
    if (mmu == 0 || framebuffer == 0 || mapping == 0 ||
        mmu->root.entries == 0 ||
        (virtual_base & (NUSANTARA_ARM64_PAGE_SIZE - 1u)) != 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_INVALID_ARGUMENT;
    if (!nusantara_arm64_fdt_framebuffer_validate(
            framebuffer, NUSANTARA_ARM64_PAGE_SIZE, &span) ||
        span.length == 0u ||
        span.base > UINT64_MAX - span.length ||
        virtual_base > UINT64_MAX - span.length)
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW;
    physical_end = span.base + span.length;
    virtual_end = virtual_base + span.length;
    if (physical_end > (UINT64_C(1) << 48) ||
        virtual_end > (UINT64_C(1) << 48) ||
        framebuffer->physical_base < span.base)
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW;
    offset = framebuffer->physical_base - span.base;
    if (offset > UINT64_MAX - virtual_base ||
        framebuffer->byte_length > UINT64_MAX - (virtual_base + offset))
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW;
    page_count = span.length / NUSANTARA_ARM64_PAGE_SIZE;
    if (page_count == 0u || page_count > (uint64_t)SIZE_MAX)
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW;

    /* Preflight the whole VA range to avoid knowingly overwriting mappings. */
    for (i = 0u; i < page_count; ++i) {
        uint64_t va = virtual_base + i * NUSANTARA_ARM64_PAGE_SIZE;
        if (nusantara_arm64_mmu_lookup_page(mmu, va) != 0u)
            return NUSANTARA_ARM64_FRAMEBUFFER_MAP_ALREADY_MAPPED;
    }
    for (i = 0u; i < page_count; ++i) {
        uint64_t va = virtual_base + i * NUSANTARA_ARM64_PAGE_SIZE;
        uint64_t pa = span.base + i * NUSANTARA_ARM64_PAGE_SIZE;
        if (!nusantara_arm64_mmu_map_framebuffer_page(mmu, va, pa)) {
            mapping->virtual_base = virtual_base;
            mapping->physical_base = framebuffer->physical_base;
            mapping->mapped_length = span.length;
            mapping->byte_length = framebuffer->byte_length;
            mapping->mapped_pages = (size_t)i;
            return NUSANTARA_ARM64_FRAMEBUFFER_MAP_MMU_FAILURE;
        }
    }
    mapping->virtual_base = virtual_base;
    mapping->pixel_virtual = virtual_base + offset;
    mapping->physical_base = framebuffer->physical_base;
    mapping->mapped_length = span.length;
    mapping->byte_length = framebuffer->byte_length;
    mapping->mapped_pages = (size_t)page_count;
    return NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK;
}
