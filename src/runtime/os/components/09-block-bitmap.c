#include "09-block-bitmap.h"
#include <stdint.h>
#include <string.h>

static int allocator_valid(const nus_fs_block_bitmap *a) {
    uint64_t required;
    if (a == 0 || a->bitmap == 0 || a->total_blocks == 0u ||
        a->first_allocatable_block > a->total_blocks) return 0;
    required = a->total_blocks / 8u + ((a->total_blocks % 8u) != 0u);
    if (required > (uint64_t)SIZE_MAX || a->bitmap_bytes < (size_t)required)
        return 0;
    return 1;
}

static int bit_get(const nus_fs_block_bitmap *a, uint64_t block) {
    size_t byte = (size_t)(block / 8u);
    unsigned shift = (unsigned)(block % 8u);
    return (a->bitmap[byte] & (uint8_t)(1u << shift)) != 0u;
}

static void bit_set(nus_fs_block_bitmap *a, uint64_t block) {
    size_t byte = (size_t)(block / 8u);
    unsigned shift = (unsigned)(block % 8u);
    a->bitmap[byte] |= (uint8_t)(1u << shift);
}

static void bit_clear(nus_fs_block_bitmap *a, uint64_t block) {
    size_t byte = (size_t)(block / 8u);
    unsigned shift = (unsigned)(block % 8u);
    a->bitmap[byte] &= (uint8_t)~(uint8_t)(1u << shift);
}

nus_fs_bitmap_result nus_fs_block_bitmap_init(
    nus_fs_block_bitmap *a, uint8_t *bitmap, size_t bitmap_bytes,
    uint64_t total_blocks, uint64_t first_allocatable_block) {
    uint64_t required, block;
    size_t i;
    if (a == 0 || bitmap == 0 || total_blocks == 0u ||
        first_allocatable_block > total_blocks) return NUS_FS_BITMAP_INVALID;
    required = total_blocks / 8u + ((total_blocks % 8u) != 0u);
    if (required > (uint64_t)SIZE_MAX || bitmap_bytes < (size_t)required)
        return NUS_FS_BITMAP_INVALID;
    memset(bitmap, 0, bitmap_bytes);
    a->bitmap = bitmap;
    a->bitmap_bytes = bitmap_bytes;
    a->total_blocks = total_blocks;
    a->first_allocatable_block = first_allocatable_block;
    a->allocated_count = first_allocatable_block;
    for (block = 0u; block < first_allocatable_block; ++block)
        bit_set(a, block);
    for (i = 0u; i < (size_t)required; ++i) {
        /* Bits beyond the physical disk are permanently unavailable. */
        if (i == (size_t)(total_blocks / 8u) && (total_blocks % 8u) != 0u) {
            unsigned valid = (unsigned)(total_blocks % 8u);
            bitmap[i] |= (uint8_t)(0xFFu << valid);
        }
    }
    return NUS_FS_BITMAP_OK;
}

nus_fs_bitmap_result nus_fs_block_allocate(
    nus_fs_block_bitmap *a, uint64_t *block_out) {
    uint64_t block;
    if (!allocator_valid(a) || block_out == 0) return NUS_FS_BITMAP_INVALID;
    for (block = a->first_allocatable_block; block < a->total_blocks; ++block) {
        if (!bit_get(a, block)) {
            bit_set(a, block);
            ++a->allocated_count;
            *block_out = block;
            return NUS_FS_BITMAP_OK;
        }
    }
    return NUS_FS_BITMAP_NO_SPACE;
}

nus_fs_bitmap_result nus_fs_block_release(
    nus_fs_block_bitmap *a, uint64_t block) {
    if (!allocator_valid(a) || block >= a->total_blocks)
        return NUS_FS_BITMAP_INVALID;
    if (block < a->first_allocatable_block) return NUS_FS_BITMAP_RESERVED;
    if (!bit_get(a, block)) return NUS_FS_BITMAP_ALREADY_FREE;
    bit_clear(a, block);
    --a->allocated_count;
    return NUS_FS_BITMAP_OK;
}

int nus_fs_block_is_allocated(
    const nus_fs_block_bitmap *a, uint64_t block) {
    if (!allocator_valid(a) || block >= a->total_blocks) return 0;
    return bit_get(a, block);
}
