#ifndef NUSANTARA_COMPONENT_09_INODE_EXTENT_MAP_IO_H
#define NUSANTARA_COMPONENT_09_INODE_EXTENT_MAP_IO_H

#include <stddef.h>
#include <stdint.h>
#include "09-inode-v2.h"
#include "09-extent-map-io.h"

typedef enum {
    NUS_FS_INODE_EXTENT_IO_OK = 0,
    NUS_FS_INODE_EXTENT_IO_INVALID = 1,
    NUS_FS_INODE_EXTENT_IO_RANGE = 2,
    NUS_FS_INODE_EXTENT_IO_BUFFER_SMALL = 3,
    NUS_FS_INODE_EXTENT_IO_DEVICE = 4,
    NUS_FS_INODE_EXTENT_IO_CORRUPT = 5
} nus_fs_inode_extent_io_result;

/* Loads the map named by an inode v2 pointer. The allocated block count must
 * exactly match the encoded map size; data extents are checked against device
 * geometry. A zero pointer is accepted only for a zero-length inode. */
nus_fs_inode_extent_io_result nus_fs_inode_extent_map_load(
    const nus_block_device *device, const nus_fs_inode_v2 *inode,
    uint8_t *buffer, size_t buffer_capacity,
    nus_fs_data_extent *extents, size_t extent_capacity,
    size_t *extent_count, uint64_t *blocks_read);

#endif
