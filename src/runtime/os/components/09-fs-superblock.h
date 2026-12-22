#ifndef NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_H
#define NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_H

#include <stddef.h>
#include <stdint.h>

#define NUS_FS_SUPERBLOCK_BYTES 64u
#define NUS_FS_SUPERBLOCK_VERSION 1u

typedef struct {
    uint32_t format_version;
    uint32_t block_size;
    uint64_t total_blocks;
    uint64_t inode_table_start;
    uint64_t inode_table_blocks;
    uint64_t data_start;
    uint64_t root_inode;
    uint64_t feature_flags;
} nus_fs_superblock;

typedef enum {
    NUS_FS_SB_OK = 0,
    NUS_FS_SB_INVALID = 1,
    NUS_FS_SB_BAD_MAGIC = 2,
    NUS_FS_SB_BAD_VERSION = 3,
    NUS_FS_SB_BAD_BLOCK_SIZE = 4,
    NUS_FS_SB_BAD_LAYOUT = 5,
    NUS_FS_SB_UNSUPPORTED_FEATURE = 6
} nus_fs_superblock_result;

/* Fixed 64-byte version-1 disk format; all integers are little-endian. */
nus_fs_superblock_result nus_fs_superblock_decode(
    const uint8_t *bytes, size_t length, nus_fs_superblock *output);
nus_fs_superblock_result nus_fs_superblock_encode(
    const nus_fs_superblock *superblock, uint8_t *bytes, size_t length);
nus_fs_superblock_result nus_fs_superblock_validate(
    const nus_fs_superblock *superblock);

#endif
