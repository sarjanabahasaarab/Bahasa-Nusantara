/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_PMM_BOOTSTRAP_H
#define NUSANTARA_ARM64_FDT_PMM_BOOTSTRAP_H
#include <stddef.h>
#include <stdint.h>
#include "boot-memory.h"
#include "memory-map.h"
typedef enum nusantara_arm64_fdt_pmm_status {
 NUSANTARA_ARM64_FDT_PMM_OK=0, NUSANTARA_ARM64_FDT_PMM_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FDT_PMM_FDT_ERROR, NUSANTARA_ARM64_FDT_PMM_MAP_ERROR,
 NUSANTARA_ARM64_FDT_PMM_CAPACITY, NUSANTARA_ARM64_FDT_PMM_BOOT_MEMORY_ERROR
} nusantara_arm64_fdt_pmm_status_t;
/* Caller supplies all arrays and bitmap storage. Extra reservations must
 * include kernel image, DTB and bitmap. Bitmap physical address is explicit:
 * this API never assumes a virtual pointer equals its physical address.
 */
nusantara_arm64_fdt_pmm_status_t nusantara_arm64_fdt_pmm_bootstrap(
 const void *fdt, size_t fdt_available_bytes,
 nusantara_os_physical_frame_allocator_t *allocator,
 uint8_t *state_map, size_t state_map_bytes,
 nusantara_os_memory_extent_t *ram_input, size_t ram_input_capacity,
 nusantara_os_memory_extent_t *reserved_input, size_t reserved_input_capacity,
 nusantara_os_memory_extent_t *ram_normalized, size_t ram_normalized_capacity,
 size_t *ram_normalized_count,
 nusantara_os_memory_extent_t *reserved_normalized,
 size_t reserved_normalized_capacity, size_t *reserved_normalized_count,
 const nusantara_os_memory_extent_t *extra_reservations,
 size_t extra_reservation_count);
#endif
