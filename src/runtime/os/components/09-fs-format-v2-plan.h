#ifndef NUSANTARA_COMPONENT_09_FS_FORMAT_V2_PLAN_H
#define NUSANTARA_COMPONENT_09_FS_FORMAT_V2_PLAN_H

#include <stdint.h>
#include "09-fs-superblock-v2.h"

typedef enum {
    NUS_FS_V2_FORMAT_PLAN_OK = 0,
    NUS_FS_V2_FORMAT_PLAN_INVALID = 1,
    NUS_FS_V2_FORMAT_PLAN_TOO_SMALL = 2,
    NUS_FS_V2_FORMAT_PLAN_OVERFLOW = 3,
    NUS_FS_V2_FORMAT_PLAN_LAYOUT = 4
} nus_fs_v2_format_plan_result;

/*
 * Pure, non-destructive geometry planner. All LBAs are relative to the
 * selected filesystem partition, not the whole disk. It does not write
 * metadata or authorize formatting.
 */
nus_fs_v2_format_plan_result nus_fs_v2_format_plan_create(
    uint64_t total_blocks,
    uint32_t block_size,
    uint64_t inode_table_blocks,
    uint64_t root_inode,
    nus_fs_superblock_v2 *superblock_out,
    uint64_t *bitmap_bytes_out);

#endif
