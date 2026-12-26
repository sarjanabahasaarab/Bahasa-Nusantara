/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-bootstrap-direct-map.h"
#include <stdint.h>
static int canonical_48(uint64_t address)
{
    uint64_t upper = address >> 48;
    uint64_t sign = (address >> 47) & 1u;
    return sign != 0u ? upper == UINT64_C(0xFFFF) : upper == 0u;
}
int nus_x86_64_bootstrap_direct_map_init(nus_x86_64_bootstrap_direct_map *map)
{
    uint64_t end;
    if (map == 0) return -1;
    map->virtual_base = NUS_X86_64_BOOTSTRAP_DIRECT_MAP_BASE;
    map->physical_limit = NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT;
    end = map->virtual_base + map->physical_limit;
    if (end < map->virtual_base || !canonical_48(map->virtual_base) ||
        !canonical_48(end - 1u) ||
        (map->virtual_base & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return -1;
    return 0;
}
int nus_x86_64_bootstrap_direct_map_resolve(void *context, uint64_t physical, uint64_t **entries)
{
    nus_x86_64_bootstrap_direct_map *map = (nus_x86_64_bootstrap_direct_map *)context;
    uint64_t virtual_address;
    if (entries == 0) return -1;
    *entries = 0;
    if (map == 0 || map->physical_limit < NUS_X86_64_PT_PAGE_SIZE ||
        (physical & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u ||
        physical == 0u || physical >= map->physical_limit ||
        map->physical_limit - physical < NUS_X86_64_PT_PAGE_SIZE)
        return -1;
    if (map->virtual_base > UINT64_MAX - physical) return -1;
    virtual_address = map->virtual_base + physical;
    if (!canonical_48(virtual_address) ||
        !canonical_48(virtual_address + NUS_X86_64_PT_PAGE_SIZE - 1u))
        return -1;
    *entries = (uint64_t *)(uintptr_t)virtual_address;
    return 0;
}

int nus_x86_64_bootstrap_direct_map_resolve_range(
    const nus_x86_64_bootstrap_direct_map *map,
    uint64_t physical, uint64_t length, uint64_t alignment,
    uintptr_t *virtual_address)
{
    uint64_t last_physical;
    uint64_t virtual_start;
    uint64_t virtual_end;
    if (virtual_address == 0) return -1;
    *virtual_address = (uintptr_t)0u;
    if (map == 0 || length == 0u || alignment == 0u ||
        (alignment & (alignment - 1u)) != 0u ||
        physical == 0u || (physical & (alignment - 1u)) != 0u ||
        physical >= map->physical_limit ||
        length - 1u > UINT64_MAX - physical)
        return -2;
    last_physical = physical + length - 1u;
    if (last_physical >= map->physical_limit) return -3;
    if (map->virtual_base > UINT64_MAX - physical) return -4;
    virtual_start = map->virtual_base + physical;
    if (length - 1u > UINT64_MAX - virtual_start) return -4;
    virtual_end = virtual_start + length - 1u;
    if (!canonical_48(virtual_start) || !canonical_48(virtual_end) ||
        (virtual_start & (alignment - 1u)) != 0u ||
        virtual_end < virtual_start)
        return -5;
    *virtual_address = (uintptr_t)virtual_start;
    return 0;
}
