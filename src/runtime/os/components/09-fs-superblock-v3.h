#ifndef NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_V3_H
#define NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_V3_H
#include <stddef.h>
#include <stdint.h>
#include "09-fs-format-v3-plan.h"
#define NUS_FS_SUPERBLOCK_V3_BYTES 160u
#define NUS_FS_SUPERBLOCK_V3_VERSION 3u
#define NUS_FS_SUPERBLOCK_V3_INODE_VERSION 2u
#define NUS_FS_SUPERBLOCK_V3_JOURNAL_VERSION 2u
typedef enum {
 NUS_FS_SB_V3_OK=0, NUS_FS_SB_V3_INVALID=1, NUS_FS_SB_V3_BAD_MAGIC=2,
 NUS_FS_SB_V3_BAD_VERSION=3, NUS_FS_SB_V3_BAD_LAYOUT=4,
 NUS_FS_SB_V3_BAD_CHECKSUM=5, NUS_FS_SB_V3_BAD_RESERVED=6
} nus_fs_superblock_v3_result;
/* Fixed 160-byte little-endian descriptor. CRC-32 covers all bytes with
 * checksum at offset 144 zeroed. */
nus_fs_superblock_v3_result nus_fs_superblock_v3_validate(const nus_fs_v3_format_layout *layout);
nus_fs_superblock_v3_result nus_fs_superblock_v3_encode(const nus_fs_v3_format_layout *layout,uint8_t *bytes,size_t capacity);
nus_fs_superblock_v3_result nus_fs_superblock_v3_decode(const uint8_t *bytes,size_t length,nus_fs_v3_format_layout *layout_out);
#endif
