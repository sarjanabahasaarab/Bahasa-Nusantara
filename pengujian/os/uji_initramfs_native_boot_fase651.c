#include "09-pmm-range-reservation.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint8_t free_map[0x800], allocated_map[0x800];
static uint32_t free_count;
static nus_pmm_range_reservation_state state = {
    free_map, allocated_map, &free_count, 0x4000u, sizeof free_map
};
static void set(uint8_t *map,uint32_t index) {
    map[index >> 3] |= (uint8_t)(1u << (index & 7u));
}
static void reset(void) {
    memset(free_map,0,sizeof free_map);
    memset(allocated_map,0,sizeof allocated_map);
    free_count=0u;
}
int main(void) {
    reset(); set(free_map,0x300u); set(free_map,0x301u); free_count=2u;
    assert(nus_pmm_reserve_physical_range(&state,0x00300123u,0x00301fffu,0x1000u)==NUS_PMM_RANGE_OK);
    assert((free_map[0x300u>>3]&(1u<<(0x300u&7u)))==0u);
    assert((free_map[0x301u>>3]&(1u<<(0x301u&7u)))==0u && free_count==0u);

    reset(); set(free_map,0x300u); set(free_map,0x301u);
    set(allocated_map,0x301u); free_count=2u;
    assert(nus_pmm_reserve_physical_range(&state,0x00300000u,0x00302000u,0x1000u)==NUS_PMM_RANGE_ALREADY_ALLOCATED);
    assert((free_map[0x300u>>3]&(1u<<(0x300u&7u)))!=0u && free_count==2u);

    reset(); set(free_map,0x300u); free_count=1u;
    assert(nus_pmm_reserve_physical_range(&state,0x00300000u,0x00302000u,0x1000u)==NUS_PMM_RANGE_NOT_FREE);
    assert((free_map[0x300u>>3]&(1u<<(0x300u&7u)))!=0u && free_count==1u);

    /* A consistent all-free bitmap with an undersized aggregate counter is
     * a counter error, not a missing-frame error. */
    reset(); set(free_map,0x300u); set(free_map,0x301u); free_count=1u;
    assert(nus_pmm_reserve_physical_range(&state,0x00300000u,0x00302000u,0x1000u)==NUS_PMM_RANGE_COUNTER_INVALID);
    assert((free_map[0x300u>>3]&(1u<<(0x300u&7u)))!=0u);
    assert((free_map[0x301u>>3]&(1u<<(0x301u&7u)))!=0u && free_count==1u);

    reset();
    state.bitmap_bytes=1u;
    assert(nus_pmm_reserve_physical_range(&state,0x00300000u,0x00301000u,0x1000u)==NUS_PMM_RANGE_INVALID);
    state.bitmap_bytes=sizeof free_map;
    assert(nus_pmm_reserve_physical_range(&state,0x03fff000u,0x04001000u,0x1000u)==NUS_PMM_RANGE_OUT_OF_RANGE);
    assert(nus_pmm_reserve_physical_range(&state,0x00300000u,0x00300000u,0x1000u)==NUS_PMM_RANGE_INVALID);
    puts("[LULUS] Phase 651: shared PMM physical-range reservation preflight and atomic failure semantics.");
    return 0;
}
