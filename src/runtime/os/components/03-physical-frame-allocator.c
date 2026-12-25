#include "03-physical-frame-allocator.h"
#include "03-memory-range.h"
#include <string.h>

static uint64_t required_bitmap_bytes(uint64_t frames) {
    return frames / 8u + (frames % 8u != 0u ? 1u : 0u);
}

static int bit_is_set(const uint8_t *bitmap, uint64_t index) {
    return (bitmap[(size_t)(index / 8u)] &
            (uint8_t)(1u << (unsigned)(index % 8u))) != 0u;
}

static void bit_set(uint8_t *bitmap, uint64_t index) {
    bitmap[(size_t)(index / 8u)] |=
        (uint8_t)(1u << (unsigned)(index % 8u));
}

static void bit_clear(uint8_t *bitmap, uint64_t index) {
    bitmap[(size_t)(index / 8u)] &=
        (uint8_t)~(uint8_t)(1u << (unsigned)(index % 8u));
}

static int allocator_valid(const nus_pmm_allocator *a) {
    uint64_t bytes;
    if (a == NULL || a->frame_count == 0u || a->frame_size == 0u ||
        a->allocated_bitmap == NULL || a->reserved_bitmap == NULL ||
        a->allocated_bitmap == a->reserved_bitmap ||
        a->frame_count > UINT64_MAX / a->frame_size ||
        a->base_address > UINT64_MAX - a->frame_count * (uint64_t)a->frame_size ||
        a->free_frames > a->frame_count || a->cursor >= a->frame_count)
        return 0;
    bytes = required_bitmap_bytes(a->frame_count);
    if (bytes > (uint64_t)SIZE_MAX || bytes > (uint64_t)a->bitmap_bytes)
        return 0;
    return 1;
}

nus_pmm_status nus_pmm_init(nus_pmm_allocator *a,
                            uint64_t base, uint64_t length,
                            uint32_t frame_size, uint8_t *allocated,
                            uint8_t *reserved, size_t bitmap_bytes) {
    uint64_t frames, needed64;
    size_t needed;
    if (a == NULL || allocated == NULL || reserved == NULL ||
        allocated == reserved || frame_size == 0u ||
        !nus_memory_range_valid((nus_memory_range){base, length}) ||
        base % frame_size != 0u || length % frame_size != 0u)
        return NUS_PMM_INVALID;
    frames = length / frame_size;
    if (frames == 0u) return NUS_PMM_INVALID;
    needed64 = required_bitmap_bytes(frames);
    if (needed64 > (uint64_t)SIZE_MAX || needed64 > (uint64_t)bitmap_bytes)
        return NUS_PMM_INVALID;
    needed = (size_t)needed64;

    memset(allocated, 0, needed);
    memset(reserved, 0, needed);
    a->base_address = base;
    a->frame_count = frames;
    a->free_frames = frames;
    a->cursor = 0u;
    a->frame_size = frame_size;
    a->bitmap_bytes = bitmap_bytes;
    a->allocated_bitmap = allocated;
    a->reserved_bitmap = reserved;
    return NUS_PMM_OK;
}

nus_pmm_status nus_pmm_reserve(nus_pmm_allocator *a,
                               uint64_t base, uint64_t length) {
    uint64_t offset, total, first, count;
    if (!allocator_valid(a) || length == 0u || base < a->base_address)
        return NUS_PMM_INVALID;
    total = a->frame_count * (uint64_t)a->frame_size;
    offset = base - a->base_address;
    if (offset > total || length > total - offset) return NUS_PMM_RANGE;
    if (offset % a->frame_size != 0u || length % a->frame_size != 0u)
        return NUS_PMM_INVALID;
    first = offset / a->frame_size;
    count = length / a->frame_size;
    {
        uint64_t newly_reserved = 0u;
        for (uint64_t i = 0u; i < count; ++i) {
            if (bit_is_set(a->allocated_bitmap, first + i))
                return NUS_PMM_CONFLICT;
            if (!bit_is_set(a->reserved_bitmap, first + i))
                ++newly_reserved;
        }
        if (newly_reserved > a->free_frames) return NUS_PMM_INVALID;
        for (uint64_t i = 0u; i < count; ++i) {
            if (!bit_is_set(a->reserved_bitmap, first + i)) {
                bit_set(a->reserved_bitmap, first + i);
                --a->free_frames;
            }
        }
    }
    return NUS_PMM_OK;
}

static int run_is_free(const nus_pmm_allocator *a, uint64_t first,
                       uint64_t count) {
    for (uint64_t i = 0u; i < count; ++i) {
        if (bit_is_set(a->allocated_bitmap, first + i) ||
            bit_is_set(a->reserved_bitmap, first + i))
            return 0;
    }
    return 1;
}

static int find_run(const nus_pmm_allocator *a, uint64_t start,
                    uint64_t limit, uint64_t count, uint64_t alignment,
                    uint64_t *found) {
    const uint64_t base_frame = a->base_address / a->frame_size;
    for (uint64_t candidate = start; candidate < limit; ++candidate) {
        if (((base_frame + candidate) % alignment) != 0u ||
            count > a->frame_count - candidate)
            continue;
        if (run_is_free(a, candidate, count)) {
            *found = candidate;
            return 1;
        }
    }
    return 0;
}

nus_pmm_status nus_pmm_alloc(nus_pmm_allocator *a, uint64_t count,
                             uint64_t alignment, uint64_t *physical) {
    uint64_t first;
    if (!allocator_valid(a) || physical == NULL || count == 0u ||
        alignment == 0u)
        return NUS_PMM_INVALID;
    if (count > a->free_frames) return NUS_PMM_NO_MEMORY;
    if (!find_run(a, a->cursor, a->frame_count, count, alignment, &first) &&
        !find_run(a, 0u, a->cursor, count, alignment, &first))
        return NUS_PMM_NO_MEMORY;

    for (uint64_t i = 0u; i < count; ++i)
        bit_set(a->allocated_bitmap, first + i);
    a->free_frames -= count;
    a->cursor = first + count;
    if (a->cursor == a->frame_count) a->cursor = 0u;
    *physical = a->base_address + first * (uint64_t)a->frame_size;
    return NUS_PMM_OK;
}

nus_pmm_status nus_pmm_free(nus_pmm_allocator *a, uint64_t physical,
                            uint64_t count) {
    uint64_t offset, total, first;
    if (!allocator_valid(a) || count == 0u || physical < a->base_address)
        return NUS_PMM_INVALID;
    total = a->frame_count * (uint64_t)a->frame_size;
    offset = physical - a->base_address;
    if (offset % a->frame_size != 0u) return NUS_PMM_INVALID;
    if (offset >= total) return NUS_PMM_RANGE;
    first = offset / a->frame_size;
    if (count > a->frame_count - first) return NUS_PMM_RANGE;
    if (count > a->frame_count - a->free_frames) return NUS_PMM_INVALID;
    for (uint64_t i = 0u; i < count; ++i) {
        if (bit_is_set(a->reserved_bitmap, first + i) ||
            !bit_is_set(a->allocated_bitmap, first + i))
            return NUS_PMM_CONFLICT;
    }
    for (uint64_t i = 0u; i < count; ++i)
        bit_clear(a->allocated_bitmap, first + i);
    a->free_frames += count;
    if (first < a->cursor) a->cursor = first;
    return NUS_PMM_OK;
}
