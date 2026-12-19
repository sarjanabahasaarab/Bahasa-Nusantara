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
