#ifndef NUSANTARA_COMPONENT_09_EXTENT_MAP_IO_H
#define NUSANTARA_COMPONENT_09_EXTENT_MAP_IO_H

#include "09-extent-map-format.h"
#include "09-block-device-io.h"

typedef enum {
    NUS_FS_EXTENT_IO_OK = 0,
    NUS_FS_EXTENT_IO_INVALID = 1,
    NUS_FS_EXTENT_IO_RANGE = 2,
    NUS_FS_EXTENT_IO_BUFFER_SMALL = 3,
    NUS_FS_EXTENT_IO_DEVICE = 4,
    NUS_FS_EXTENT_IO_CORRUPT = 5
} nus_fs_extent_io_result;

/*
 * The caller owns the metadata region and supplies its starting LBA.
 * buffer must hold the encoded map rounded up to whole device blocks.
 * Store zero-pads the final block. No inode/superblock pointer is implied.
 */
nus_fs_extent_io_result nus_fs_extent_map_store(
    const nus_block_device *device, uint64_t metadata_lba,
    const nus_fs_data_extent *extents, size_t extent_count,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_written);

/* Reads and validates a map from the caller-selected metadata LBA. */
nus_fs_extent_io_result nus_fs_extent_map_load(
    const nus_block_device *device, uint64_t metadata_lba,
    uint8_t *buffer, size_t buffer_capacity,
    nus_fs_data_extent *extents, size_t extent_capacity,
    size_t *extent_count, uint64_t *blocks_read);

#endif
