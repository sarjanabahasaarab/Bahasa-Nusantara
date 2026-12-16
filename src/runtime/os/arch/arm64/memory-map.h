/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_MEMORY_MAP_H
#define NUSANTARA_ARM64_MEMORY_MAP_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-memory.h"
typedef enum nusantara_arm64_memory_map_status {
 NUSANTARA_ARM64_MEMORY_MAP_OK=0, NUSANTARA_ARM64_MEMORY_MAP_INVALID_ARGUMENT,
 NUSANTARA_ARM64_MEMORY_MAP_INVALID_FDT, NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE,
 NUSANTARA_ARM64_MEMORY_MAP_CAPACITY
} nusantara_arm64_memory_map_status_t;
nusantara_arm64_memory_map_status_t nusantara_arm64_fdt_extract_reserve_map(
 const void *blob,size_t available_bytes,nusantara_os_memory_extent_t *out,
 size_t capacity,size_t *count);
nusantara_arm64_memory_map_status_t nusantara_arm64_memory_map_normalize(
 const nusantara_os_memory_extent_t *ram_in,size_t ram_count,
 const nusantara_os_memory_extent_t *reserved_in,size_t reserved_count,
 nusantara_os_memory_extent_t *ram_out,size_t ram_capacity,size_t *ram_out_count,
 nusantara_os_memory_extent_t *reserved_out,size_t reserved_capacity,size_t *reserved_out_count);
#endif
