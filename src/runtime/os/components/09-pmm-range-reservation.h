/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_COMPONENT_09_PMM_RANGE_RESERVATION_H
#define NUSANTARA_COMPONENT_09_PMM_RANGE_RESERVATION_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    volatile uint8_t *free_bitmap;
    volatile const uint8_t *allocated_bitmap;
    volatile uint32_t *free_frame_count;
    uint32_t frame_count;
    size_t bitmap_bytes;
} nus_pmm_range_reservation_state;
typedef enum {
    NUS_PMM_RANGE_OK=0,
    NUS_PMM_RANGE_INVALID=1,
    NUS_PMM_RANGE_OUT_OF_RANGE=2,
    NUS_PMM_RANGE_ALREADY_ALLOCATED=3,
    NUS_PMM_RANGE_NOT_FREE=4,
    NUS_PMM_RANGE_COUNTER_INVALID=5
} nus_pmm_range_result;
/* Reserve every page intersecting [physical_start, physical_end), atomically
 * with respect to validation: no bitmap/counter writes occur unless all pages
 * are free and none is allocator-owned. Caller serializes this early-boot API.
 */
nus_pmm_range_result nus_pmm_reserve_physical_range(
    nus_pmm_range_reservation_state *state,
    uint64_t physical_start, uint64_t physical_end, uint64_t page_size);
#endif
