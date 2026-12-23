#ifndef NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_V2_H
#define NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_V2_H

#include <stddef.h>
#include <stdint.h>

#define NUS_FS_SUPERBLOCK_V2_BYTES 128u
#define NUS_FS_SUPERBLOCK_V2_VERSION 2u
#define NUS_FS_INODE_V2_RECORD_BYTES 80u
#define NUS_FS_EXTENT_V1_RECORD_BYTES 24u

typedef struct {
    uint32_t format_version;
    uint32_t superblock_bytes;
    uint32_t block_size;
    uint32_t inode_record_version;
    uint32_t inode_record_bytes;
    uint32_t extent_record_version;
    uint32_t extent_record_bytes;
    uint64_t total_blocks;
    uint64_t bitmap_start;
    uint64_t bitmap_blocks;
    uint64_t inode_table_start;
    uint64_t inode_table_blocks;
    uint64_t data_start;
    uint64_t root_inode;
    uint64_t feature_flags;
} nus_fs_superblock_v2;

typedef enum {
    NUS_FS_SB_V2_OK = 0,
    NUS_FS_SB_V2_INVALID = 1,
    NUS_FS_SB_V2_BAD_MAGIC = 2,
    NUS_FS_SB_V2_BAD_VERSION = 3,
    NUS_FS_SB_V2_BAD_BLOCK_SIZE = 4,
    NUS_FS_SB_V2_BAD_LAYOUT = 5,
    NUS_FS_SB_V2_UNSUPPORTED_FEATURE = 6,
    NUS_FS_SB_V2_BAD_RECORD_FORMAT = 7,
    NUS_FS_SB_V2_BAD_RESERVED = 8
} nus_fs_superblock_v2_result;

/* 128-byte little-endian on-disk format. Block zero is reserved for this
 * superblock; bitmap and inode table must be disjoint and precede data. */
nus_fs_superblock_v2_result nus_fs_superblock_v2_validate(
    const nus_fs_superblock_v2 *superblock);
nus_fs_superblock_v2_result nus_fs_superblock_v2_decode(
    const uint8_t *bytes, size_t length, nus_fs_superblock_v2 *output);
nus_fs_superblock_v2_result nus_fs_superblock_v2_encode(
    const nus_fs_superblock_v2 *superblock, uint8_t *bytes, size_t length);

#endif
