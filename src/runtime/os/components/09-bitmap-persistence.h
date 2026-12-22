#ifndef NUSANTARA_COMPONENT_09_BITMAP_PERSISTENCE_H
#define NUSANTARA_COMPONENT_09_BITMAP_PERSISTENCE_H

#include <stddef.h>
#include <stdint.h>
#include "09-block-device-io.h"

typedef enum {
    NUS_FS_BITMAP_IO_OK = 0,
    NUS_FS_BITMAP_IO_INVALID = 1,
    NUS_FS_BITMAP_IO_CAPACITY = 2,
    NUS_FS_BITMAP_IO_DEVICE = 3
} nus_fs_bitmap_io_result;

/*
 * Stores/loads the raw bitmap bytes in whole device blocks.
 * The caller supplies scratch space for the block-rounded transfer.
 * Unused bytes in the final device block are written as zero and ignored
 * when loading. The bitmap itself is not modified if a read fails.
 */
nus_fs_bitmap_io_result nus_fs_block_bitmap_store(
    const nus_block_device *device, uint64_t bitmap_lba,
    uint64_t total_blocks, const uint8_t *bitmap, size_t bitmap_capacity,
    uint8_t *scratch, size_t scratch_capacity);

nus_fs_bitmap_io_result nus_fs_block_bitmap_load(
    const nus_block_device *device, uint64_t bitmap_lba,
    uint64_t total_blocks, uint8_t *bitmap, size_t bitmap_capacity,
    uint8_t *scratch, size_t scratch_capacity);

#endif
