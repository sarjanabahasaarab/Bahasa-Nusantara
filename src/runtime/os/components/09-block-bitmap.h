#ifndef NUSANTARA_COMPONENT_09_BLOCK_BITMAP_H
#define NUSANTARA_COMPONENT_09_BLOCK_BITMAP_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t *bitmap;
    size_t bitmap_bytes;
    uint64_t total_blocks;
    uint64_t first_allocatable_block;
    uint64_t allocated_count;
} nus_fs_block_bitmap;

typedef enum {
    NUS_FS_BITMAP_OK = 0,
    NUS_FS_BITMAP_INVALID = 1,
    NUS_FS_BITMAP_NO_SPACE = 2,
    NUS_FS_BITMAP_ALREADY_FREE = 3,
    NUS_FS_BITMAP_RESERVED = 4
} nus_fs_bitmap_result;

/* Caller owns bitmap memory. Blocks below first_allocatable_block are reserved. */
nus_fs_bitmap_result nus_fs_block_bitmap_init(
    nus_fs_block_bitmap *allocator, uint8_t *bitmap, size_t bitmap_bytes,
    uint64_t total_blocks, uint64_t first_allocatable_block);
nus_fs_bitmap_result nus_fs_block_allocate(
    nus_fs_block_bitmap *allocator, uint64_t *block_out);
nus_fs_bitmap_result nus_fs_block_release(
    nus_fs_block_bitmap *allocator, uint64_t block);
int nus_fs_block_is_allocated(
    const nus_fs_block_bitmap *allocator, uint64_t block);

#endif
