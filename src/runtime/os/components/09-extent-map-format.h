#ifndef NUSANTARA_COMPONENT_09_EXTENT_MAP_FORMAT_H
#define NUSANTARA_COMPONENT_09_EXTENT_MAP_FORMAT_H

#include <stddef.h>
#include <stdint.h>
#include "09-file-data-io.h"

#define NUS_FS_EXTENT_MAP_HEADER_BYTES 24u
#define NUS_FS_EXTENT_MAP_RECORD_BYTES 24u
#define NUS_FS_EXTENT_MAP_VERSION 1u

typedef enum {
    NUS_FS_EXTENT_MAP_OK = 0,
    NUS_FS_EXTENT_MAP_INVALID = 1,
    NUS_FS_EXTENT_MAP_CORRUPT = 2,
    NUS_FS_EXTENT_MAP_BUFFER_SMALL = 3,
    NUS_FS_EXTENT_MAP_CAPACITY = 4
} nus_fs_extent_map_result;

/*
 * Version-1 byte format: 8-byte magic "NUSEXT01", 4-byte version,
 * 4-byte record size, 8-byte record count, then 24-byte records:
 * logical block, physical LBA, block count (little-endian u64 each).
 */
nus_fs_extent_map_result nus_fs_extent_map_encode(
    const nus_fs_data_extent *extents, size_t extent_count,
    uint8_t *bytes, size_t capacity, size_t *written);
nus_fs_extent_map_result nus_fs_extent_map_decode(
    const uint8_t *bytes, size_t length,
    nus_fs_data_extent *extents, size_t extent_capacity,
    size_t *extent_count);

#endif
