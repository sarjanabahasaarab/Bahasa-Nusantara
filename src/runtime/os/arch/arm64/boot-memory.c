/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-memory.h"

static int range_inside_one_extent(
    const nusantara_os_memory_extent_t *extents,
    size_t extent_count,
    uint64_t base,
    uint64_t length)
{
    size_t i;
    uint64_t end;

    if (length == 0u || base > UINT64_MAX - length)
        return 0;
    end = base + length;

    for (i = 0u; i < extent_count; ++i) {
        uint64_t extent_end;
        if (extents[i].length == 0u ||
            extents[i].base > UINT64_MAX - extents[i].length)
            return 0;
        extent_end = extents[i].base + extents[i].length;
        if (base >= extents[i].base && end <= extent_end)
            return 1;
    }
    return 0;
}

nusantara_arm64_boot_memory_status_t nusantara_arm64_boot_memory_init(
    nusantara_os_physical_frame_allocator_t *allocator,
    const nusantara_os_memory_extent_t *ram_extents,
    size_t ram_extent_count,
    uint8_t *state_map,
    size_t state_map_bytes,
    const nusantara_arm64_boot_reservation_t *reservations,
    size_t reservation_count)
{
    size_t i;
    nusantara_os_pmm_status_t status;

    if (allocator == 0 || ram_extents == 0 || ram_extent_count == 0u ||
        state_map == 0 || (reservation_count != 0u && reservations == 0))
        return NUSANTARA_ARM64_BOOT_MEMORY_INVALID_ARGUMENT;

    /* Validate every reservation before initializing or mutating the PMM. */
    for (i = 0u; i < reservation_count; ++i) {
        if ((reservations[i].base & (NUSANTARA_OS_PAGE_SIZE - 1u)) != 0u ||
            (reservations[i].length & (NUSANTARA_OS_PAGE_SIZE - 1u)) != 0u ||
            !range_inside_one_extent(ram_extents, ram_extent_count,
                                     reservations[i].base,
                                     reservations[i].length))
            return NUSANTARA_ARM64_BOOT_MEMORY_INVALID_RANGE;
    }

    status = nusantara_os_pmm_init(allocator, ram_extents, ram_extent_count,
                                   state_map, state_map_bytes);
    if (status != NUSANTARA_OS_PMM_OK)
        return NUSANTARA_ARM64_BOOT_MEMORY_PMM_ERROR;

    for (i = 0u; i < reservation_count; ++i) {
        status = nusantara_os_pmm_reserve(allocator, reservations[i].base,
                                          reservations[i].length);
        if (status != NUSANTARA_OS_PMM_OK) {
            allocator->initialized = 0u;
            return NUSANTARA_ARM64_BOOT_MEMORY_PMM_ERROR;
        }
    }

    return NUSANTARA_ARM64_BOOT_MEMORY_OK;
}
