/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-map.h"
nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_unmap_range(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_framebuffer_mapping_t *mapping)
{
    uint64_t physical_page_base, expected_length;
    unsigned attribute_index;
    if (mmu == 0 || mapping == 0 || mapping->mapped_pages == 0u ||
        mapping->mapped_pages > UINT64_MAX / NUSANTARA_ARM64_PAGE_SIZE ||
        (mapping->virtual_base & (NUSANTARA_ARM64_PAGE_SIZE - 1u)) != 0u ||
        (mapping->memory_kind != NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED &&
         mapping->memory_kind != NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY))
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_INVALID_ARGUMENT;
    expected_length = (uint64_t)mapping->mapped_pages * NUSANTARA_ARM64_PAGE_SIZE;
    if (mapping->mapped_length != expected_length ||
        mapping->physical_base > UINT64_MAX - mapping->byte_length ||
        mapping->byte_length == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW;
    physical_page_base = mapping->physical_base &
        ~((uint64_t)NUSANTARA_ARM64_PAGE_SIZE - 1u);
    if (mapping->physical_base - physical_page_base >= expected_length ||
        mapping->byte_length > expected_length -
            (mapping->physical_base - physical_page_base))
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW;
    attribute_index =
        mapping->memory_kind == NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED ? 2u : 1u;
    if (!nusantara_arm64_mmu_unmap_range(
            mmu, mapping->virtual_base, physical_page_base,
            expected_length, attribute_index))
        return NUSANTARA_ARM64_FRAMEBUFFER_MAP_MMU_FAILURE;
    return NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK;
}
