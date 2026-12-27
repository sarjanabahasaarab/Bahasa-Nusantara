/* SPDX-License-Identifier: Apache-2.0 */
#include "09-pmm-range-reservation.h"
#include <stddef.h>
#include <stdint.h>
static int bit_test(volatile const uint8_t *bitmap, uint32_t index) {
    return (bitmap[index >> 3] & (uint8_t)(1u << (index & 7u))) != 0u;
}
static void bit_clear(volatile uint8_t *bitmap, uint32_t index) {
    bitmap[index >> 3] = (uint8_t)(bitmap[index >> 3] &
        (uint8_t)~(uint8_t)(1u << (index & 7u)));
}
nus_pmm_range_result nus_pmm_reserve_physical_range(
    nus_pmm_range_reservation_state *state,
    uint64_t physical_start, uint64_t physical_end, uint64_t page_size) {
    uint64_t page_start, page_end, first, limit, index, count;
    if (state == 0 || state->free_bitmap == 0 ||
        state->allocated_bitmap == 0 || state->free_frame_count == 0 ||
        state->frame_count == 0u ||
        state->bitmap_bytes < (size_t)(state->frame_count / 8u +
            ((state->frame_count % 8u) != 0u ? 1u : 0u)) ||
        physical_start == 0u ||
        physical_end <= physical_start || page_size == 0u ||
        (page_size & (page_size - 1u)) != 0u ||
        (uint64_t)state->frame_count > UINT64_MAX / page_size)
        return NUS_PMM_RANGE_INVALID;
    if (physical_end > (uint64_t)state->frame_count * page_size ||
        physical_end > UINT64_MAX - (page_size - 1u))
        return NUS_PMM_RANGE_OUT_OF_RANGE;
    page_start = physical_start & ~(page_size - 1u);
    page_end = (physical_end + page_size - 1u) & ~(page_size - 1u);
    first = page_start / page_size;
    limit = page_end / page_size;
    if (limit <= first || limit > state->frame_count)
        return NUS_PMM_RANGE_OUT_OF_RANGE;
    count = limit - first;

    /* Diagnose per-frame ownership before checking the aggregate counter.
     * A bitmap hole is NOT_FREE; COUNTER_INVALID is reserved for a range whose
     * every frame is free but whose published count cannot cover the range. */
    for (index = first; index < limit; ++index) {
        uint32_t frame = (uint32_t)index;
        if (bit_test(state->allocated_bitmap, frame))
            return NUS_PMM_RANGE_ALREADY_ALLOCATED;
        if (!bit_test(state->free_bitmap, frame))
            return NUS_PMM_RANGE_NOT_FREE;
    }
    if (count > UINT32_MAX || *state->free_frame_count < (uint32_t)count)
        return NUS_PMM_RANGE_COUNTER_INVALID;
    for (index = first; index < limit; ++index)
        bit_clear(state->free_bitmap, (uint32_t)index);
    *state->free_frame_count -= (uint32_t)count;
    return NUS_PMM_RANGE_OK;
}
