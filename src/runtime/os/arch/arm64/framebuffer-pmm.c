/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-pmm.h"

static int extent_end(const nusantara_os_memory_extent_t *e, uint64_t *end) {
    if (e == 0 || end == 0 || e->length == 0u ||
        e->base > UINT64_MAX - e->length) return 0;
    *end = e->base + e->length;
    return 1;
}

nusantara_arm64_framebuffer_pmm_status_t
nusantara_arm64_framebuffer_pmm_prepare(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    uint64_t page_size,
    const nusantara_os_memory_extent_t *ram_extents,
    size_t ram_count,
    nusantara_os_memory_extent_t *extra_reservations,
    size_t extra_capacity,
    size_t *extra_count,
    nusantara_arm64_framebuffer_memory_kind_t *kind)
{
    nusantara_os_memory_extent_t reservation;
    uint64_t fb_end;
    size_t i, containing = 0u, containing_index = 0u;
    int overlaps = 0;

    if (framebuffer == 0 || ram_extents == 0 || ram_count == 0u ||
        extra_reservations == 0 || extra_count == 0 || kind == 0 ||
        *extra_count > extra_capacity)
        return NUSANTARA_ARM64_FRAMEBUFFER_PMM_INVALID_ARGUMENT;

    if (!nusantara_arm64_fdt_framebuffer_validate(framebuffer, page_size,
                                                   &reservation) ||
        !extent_end(&reservation, &fb_end))
        return NUSANTARA_ARM64_FRAMEBUFFER_PMM_RESERVATION_ERROR;

    for (i = 0u; i < ram_count; ++i) {
        uint64_t ram_end;
        if (!extent_end(&ram_extents[i], &ram_end))
            return NUSANTARA_ARM64_FRAMEBUFFER_PMM_INVALID_EXTENT;
        if (reservation.base < ram_end && ram_extents[i].base < fb_end) {
            overlaps = 1;
            if (reservation.base >= ram_extents[i].base && fb_end <= ram_end) {
                ++containing;
                containing_index = i;
            }
        }
    }

    if (containing > 1u)
        return NUSANTARA_ARM64_FRAMEBUFFER_PMM_AMBIGUOUS_RAM;
    if (containing == 0u) {
        if (overlaps)
            return NUSANTARA_ARM64_FRAMEBUFFER_PMM_PARTIAL_RAM_OVERLAP;
        *kind = NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY;
        return NUSANTARA_ARM64_FRAMEBUFFER_PMM_OK;
    }

    (void)containing_index;
    if (*extra_count >= extra_capacity)
        return NUSANTARA_ARM64_FRAMEBUFFER_PMM_CAPACITY;
    extra_reservations[*extra_count] = reservation;
    ++(*extra_count);
    *kind = NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED;
    return NUSANTARA_ARM64_FRAMEBUFFER_PMM_OK;
}
