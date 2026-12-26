/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-bootstrap-direct-map.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void)
{
    nus_x86_64_bootstrap_direct_map map = {0};
    uint64_t *entries = (uint64_t *)(uintptr_t)1u;
    const uint64_t frame = UINT64_C(0x00300000);
    assert(nus_x86_64_bootstrap_direct_map_init(&map) == 0);
    assert(map.virtual_base == NUS_X86_64_BOOTSTRAP_DIRECT_MAP_BASE);
    assert(map.physical_limit == NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT);
    assert(nus_x86_64_bootstrap_direct_map_resolve(&map, frame, &entries) == 0);
    assert((uintptr_t)entries == (uintptr_t)(NUS_X86_64_BOOTSTRAP_DIRECT_MAP_BASE + frame));
    {
        uintptr_t alias = (uintptr_t)1u;
        assert(nus_x86_64_bootstrap_direct_map_resolve_range(
            &map, frame, 8192u, 4096u, &alias) == 0);
        assert(alias == (uintptr_t)(map.virtual_base + frame));
        alias = (uintptr_t)1u;
        assert(nus_x86_64_bootstrap_direct_map_resolve_range(
            &map, frame + 1u, 4096u, 4096u, &alias) != 0 && alias == 0u);
        alias = (uintptr_t)1u;
        assert(nus_x86_64_bootstrap_direct_map_resolve_range(
            &map, NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT - 4096u,
            8192u, 4096u, &alias) != 0 && alias == 0u);
    }
    entries = (uint64_t *)(uintptr_t)1u;
    assert(nus_x86_64_bootstrap_direct_map_resolve(&map, 0u, &entries) != 0 && entries == 0);
    entries = (uint64_t *)(uintptr_t)1u;
    assert(nus_x86_64_bootstrap_direct_map_resolve(&map, frame + 1u, &entries) != 0 && entries == 0);
    entries = (uint64_t *)(uintptr_t)1u;
    assert(nus_x86_64_bootstrap_direct_map_resolve(&map, NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT, &entries) != 0 && entries == 0);
    entries = (uint64_t *)(uintptr_t)1u;
    assert(nus_x86_64_bootstrap_direct_map_resolve(&map, NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT - NUS_X86_64_PT_PAGE_SIZE + 1u, &entries) != 0 && entries == 0);
    puts("Phase 596: bounded bootstrap direct-map resolver: PASS");
    return 0;
}
