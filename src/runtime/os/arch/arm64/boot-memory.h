/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_MEMORY_H
#define NUSANTARA_ARM64_BOOT_MEMORY_H

#include <stddef.h>
#include <stdint.h>
#include "../../memory/physical-frame-allocator.h"

typedef struct nusantara_arm64_boot_reservation {
    uint64_t base;
    uint64_t length;
} nusantara_arm64_boot_reservation_t;

typedef enum nusantara_arm64_boot_memory_status {
    NUSANTARA_ARM64_BOOT_MEMORY_OK = 0,
    NUSANTARA_ARM64_BOOT_MEMORY_INVALID_ARGUMENT,
    NUSANTARA_ARM64_BOOT_MEMORY_INVALID_RANGE,
    NUSANTARA_ARM64_BOOT_MEMORY_PMM_ERROR
} nusantara_arm64_boot_memory_status_t;

/* Initializes a PMM from already-discovered RAM extents and reserves every
 * boot-owned range before the allocator is exposed to normal kernel users.
 * Each reservation must fit wholly inside one RAM extent. Storage is owned by
 * the caller; no heap or platform/MMU assumptions are made.
 */
nusantara_arm64_boot_memory_status_t nusantara_arm64_boot_memory_init(
    nusantara_os_physical_frame_allocator_t *allocator,
    const nusantara_os_memory_extent_t *ram_extents,
    size_t ram_extent_count,
    uint8_t *state_map,
    size_t state_map_bytes,
    const nusantara_arm64_boot_reservation_t *reservations,
    size_t reservation_count);

/* Phase 150: consume normalized RAM and reservation extents directly. */
nusantara_arm64_boot_memory_status_t nusantara_arm64_boot_memory_init_from_map(
    nusantara_os_physical_frame_allocator_t *allocator,
    const nusantara_os_memory_extent_t *ram_extents, size_t ram_extent_count,
    uint8_t *state_map, size_t state_map_bytes,
    const nusantara_os_memory_extent_t *reserved_extents, size_t reserved_extent_count);

#endif
