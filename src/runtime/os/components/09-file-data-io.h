#ifndef NUSANTARA_COMPONENT_09_FILE_DATA_IO_H
#define NUSANTARA_COMPONENT_09_FILE_DATA_IO_H

#include <stddef.h>
#include <stdint.h>
#include "09-block-device-io.h"

typedef struct {
    uint64_t logical_block;
    uint64_t physical_lba;
    uint64_t block_count;
} nus_fs_data_extent;

typedef enum {
    NUS_FS_DATA_OK = 0,
    NUS_FS_DATA_INVALID = 1,
    NUS_FS_DATA_RANGE = 2,
    NUS_FS_DATA_BUFFER_SMALL = 3,
    NUS_FS_DATA_DEVICE = 4,
    NUS_FS_DATA_EXTENT_CORRUPT = 5
} nus_fs_data_result;

/*
 * Reads a file described by ordered, contiguous logical extents.
 * The extent map is supplied by the caller; this module does not define
 * or persist an inode mapping format. scratch must hold one device block.
 */
nus_fs_data_result nus_fs_file_read_extents(
    const nus_block_device *device,
    const nus_fs_data_extent *extents, size_t extent_count,
    uint64_t file_size,
    void *output, size_t output_capacity,
    uint8_t *scratch, size_t scratch_capacity);

/*
 * Writes file bytes into caller-reserved, not-yet-published data extents.
 * first_data_lba protects filesystem metadata from accidental overwrite.
 * Extents must cover exactly ceil(file_size / block_size) blocks. The final
 * physical block is zero-padded. Caller must flush data before publishing
 * allocation/inode/directory metadata in a separate durable transaction.
 * A failed write may leave bytes in still-unallocated blocks; metadata must
 * remain unpublished and those blocks must not be exposed to readers.
 */
nus_fs_data_result nus_fs_file_write_extents(
    const nus_block_device *device,
    uint64_t first_data_lba,
    const nus_fs_data_extent *extents, size_t extent_count,
    const void *input, size_t input_length,
    uint8_t *scratch, size_t scratch_capacity,
    uint64_t *blocks_written);

#endif
