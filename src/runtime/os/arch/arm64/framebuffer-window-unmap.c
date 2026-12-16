/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-window-map.h"
nusantara_arm64_framebuffer_window_map_status_t
nusantara_arm64_framebuffer_window_unmap(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_mmu_t *mmu,
    nusantara_arm64_framebuffer_window_mapping_t *mapping)
{
    nusantara_arm64_framebuffer_map_status_t status;
    if (window == 0 || mmu == 0 || mapping == 0 ||
        mapping->lease.length == 0u || mapping->lease.generation == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_INVALID_ARGUMENT;
    if (mapping->requires_page_table_rebuild)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_RECOVERY_REQUIRED;
    if (mapping->active) {
        status = nusantara_arm64_framebuffer_unmap_range(mmu, &mapping->mapping);
        if (status != NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK)
            return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_UNMAP_ERROR;
        mapping->active = 0;
    }
    if (nusantara_arm64_framebuffer_window_release(
            window, &mapping->lease) != NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_RELEASE_ERROR;
    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK;
}
nusantara_arm64_framebuffer_window_map_status_t
nusantara_arm64_framebuffer_window_release_after_rebuild(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_mapping_t *mapping)
{
    if (window == 0 || mapping == 0 ||
        mapping->lease.length == 0u || mapping->lease.generation == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_INVALID_ARGUMENT;
    if (!mapping->requires_page_table_rebuild)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_INVALID_ARGUMENT;
    /* The caller attests page tables were rebuilt and TLB invalidation done. */
    mapping->active = 0;
    mapping->requires_page_table_rebuild = 0;
    if (nusantara_arm64_framebuffer_window_release(
            window, &mapping->lease) != NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_RELEASE_ERROR;
    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK;
}
