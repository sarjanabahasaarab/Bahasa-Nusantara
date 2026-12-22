#ifndef NUSANTARA_COMPONENT_09_INODE_V2_H
#define NUSANTARA_COMPONENT_09_INODE_V2_H

#include <stddef.h>
#include <stdint.h>
#include "09-file-metadata.h"

#define NUS_FS_INODE_V2_RECORD_BYTES 80u
#define NUS_FS_INODE_V2_VERSION 2u

typedef struct {
    nus_fs_metadata metadata;
    uint64_t extent_map_lba;
    uint64_t extent_map_blocks;
} nus_fs_inode_v2;

typedef enum {
    NUS_FS_INODE_V2_OK = 0,
    NUS_FS_INODE_V2_INVALID = 1,
    NUS_FS_INODE_V2_CORRUPT = 2,
    NUS_FS_INODE_V2_BUFFER_SMALL = 3,
    NUS_FS_INODE_V2_RANGE = 4
} nus_fs_inode_v2_result;

/*
 * Version-2 fixed record: the v1 metadata fields at bytes 0..55,
 * extent-map start LBA at 56..63, extent-map block count at 64..71,
 * version u32 at 72..75, and four reserved zero bytes at 76..79. No v1 record is reinterpreted.
 */
nus_fs_inode_v2_result nus_fs_inode_v2_encode(
    const nus_fs_inode_v2 *inode, uint8_t *bytes, size_t length);
nus_fs_inode_v2_result nus_fs_inode_v2_decode(
    const uint8_t *bytes, size_t length, nus_fs_inode_v2 *inode);

#endif
