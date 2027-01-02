#ifndef NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_V2_H
#define NUSANTARA_COMPONENT_09_FS_SUPERBLOCK_V2_H
#include <stddef.h>
#include <stdint.h>
#define NUS_FS_SUPERBLOCK_V2_BYTES 128u
#define NUS_FS_SUPERBLOCK_V2_VERSION 2u
#define NUS_FS_INODE_V2_RECORD_BYTES 80u
#define NUS_FS_EXTENT_V1_RECORD_BYTES 24u
#define NUS_FS_DIRECTORY_V2_RECORD_BYTES 88u
typedef struct {
 uint32_t format_version,superblock_bytes,block_size,inode_record_version,inode_record_bytes,extent_record_version,extent_record_bytes;
 uint64_t total_blocks,bitmap_start,bitmap_blocks,inode_table_start,inode_table_blocks,data_start,root_inode,feature_flags;
 uint32_t directory_record_version,directory_record_bytes;
 uint64_t directory_table_start,directory_table_blocks;
} nus_fs_superblock_v2;
typedef enum {NUS_FS_SB_V2_OK=0,NUS_FS_SB_V2_INVALID=1,NUS_FS_SB_V2_BAD_MAGIC=2,NUS_FS_SB_V2_BAD_VERSION=3,NUS_FS_SB_V2_BAD_BLOCK_SIZE=4,NUS_FS_SB_V2_BAD_LAYOUT=5,NUS_FS_SB_V2_UNSUPPORTED_FEATURE=6,NUS_FS_SB_V2_BAD_RECORD_FORMAT=7,NUS_FS_SB_V2_BAD_RESERVED=8} nus_fs_superblock_v2_result;
/* Directory metadata uses former reserved bytes 100..123; 124..127 stay reserved. */
nus_fs_superblock_v2_result nus_fs_superblock_v2_validate(const nus_fs_superblock_v2 *superblock);
nus_fs_superblock_v2_result nus_fs_superblock_v2_decode(const uint8_t *bytes,size_t length,nus_fs_superblock_v2 *output);
nus_fs_superblock_v2_result nus_fs_superblock_v2_encode(const nus_fs_superblock_v2 *superblock,uint8_t *bytes,size_t length);
#endif
