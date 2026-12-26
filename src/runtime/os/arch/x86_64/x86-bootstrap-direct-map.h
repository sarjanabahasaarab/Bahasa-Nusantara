/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_BOOTSTRAP_DIRECT_MAP_H
#define NUSANTARA_X86_64_BOOTSTRAP_DIRECT_MAP_H
#include "x86-bootstrap-pmm-page-table.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_BOOTSTRAP_DIRECT_MAP_BASE UINT64_C(0xFFFF800000000000)
#define NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT UINT64_C(0x04000000)
typedef struct nus_x86_64_bootstrap_direct_map {
    uint64_t virtual_base;
    uint64_t physical_limit;
} nus_x86_64_bootstrap_direct_map;
int nus_x86_64_bootstrap_direct_map_init(nus_x86_64_bootstrap_direct_map *map);
int nus_x86_64_bootstrap_direct_map_resolve(void *context, uint64_t physical, uint64_t **entries);
/* Resolve a complete byte range through the established direct map. */
int nus_x86_64_bootstrap_direct_map_resolve_range(
    const nus_x86_64_bootstrap_direct_map *map,
    uint64_t physical, uint64_t length, uint64_t alignment,
    uintptr_t *virtual_address);
#ifdef __cplusplus
}
#endif
#endif
