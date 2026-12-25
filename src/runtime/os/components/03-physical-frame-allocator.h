#ifndef NUSANTARA_COMPONENT_03_PHYSICAL_FRAME_ALLOCATOR_H
#define NUSANTARA_COMPONENT_03_PHYSICAL_FRAME_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t base_address;
    uint64_t frame_count;
    uint64_t free_frames;
    uint64_t cursor;
    uint32_t frame_size;
    size_t bitmap_bytes;
    uint8_t *allocated_bitmap;
    uint8_t *reserved_bitmap;
} nus_pmm_allocator;

typedef enum {
    NUS_PMM_OK = 0,
    NUS_PMM_INVALID = -1,
    NUS_PMM_NO_MEMORY = -2,
    NUS_PMM_RANGE = -3,
    NUS_PMM_CONFLICT = -4
} nus_pmm_status;

/*
 * Initializes caller-owned, separate allocation/reservation bitmaps.
 * Both buffers must be at least ceil(frame_count / 8) bytes and must not overlap.
 */
nus_pmm_status nus_pmm_init(nus_pmm_allocator *allocator,
                            uint64_t base_address, uint64_t length,
                            uint32_t frame_size,
                            uint8_t *allocated_bitmap,
                            uint8_t *reserved_bitmap,
                            size_t bitmap_bytes);
nus_pmm_status nus_pmm_reserve(nus_pmm_allocator *allocator,
                               uint64_t base_address, uint64_t length);
nus_pmm_status nus_pmm_alloc(nus_pmm_allocator *allocator,
                             uint64_t frame_count, uint64_t alignment_frames,
                             uint64_t *physical_address);
nus_pmm_status nus_pmm_free(nus_pmm_allocator *allocator,
                            uint64_t physical_address, uint64_t frame_count);

#endif
