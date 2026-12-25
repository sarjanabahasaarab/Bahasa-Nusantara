#ifndef NUSANTARA_COMPONENT_09_FS_FORMAT_V3_PLAN_H
#define NUSANTARA_COMPONENT_09_FS_FORMAT_V3_PLAN_H

#include <stdint.h>

#define NUS_FS_V3_LAYOUT_VERSION 3u
#define NUS_FS_V3_DIRECTORY_RECORD_BYTES 88u
#define NUS_FS_V3_JOURNAL_MIN_BLOCKS 12u

typedef struct {
    uint32_t layout_version;
    uint32_t block_size;
    uint64_t total_blocks;
    uint64_t root_inode;
    uint64_t bitmap_start;
    uint64_t bitmap_blocks;
    uint64_t bitmap_bytes;
    uint64_t inode_table_start;
    uint64_t inode_table_blocks;
    uint64_t directory_start;
    uint64_t directory_blocks;
    uint64_t directory_capacity;
    uint64_t journal_start;
    uint64_t journal_blocks;
    uint64_t data_start;
} nus_fs_v3_format_layout;

typedef enum {
    NUS_FS_V3_PLAN_OK = 0,
    NUS_FS_V3_PLAN_INVALID = 1,
    NUS_FS_V3_PLAN_TOO_SMALL = 2,
    NUS_FS_V3_PLAN_OVERFLOW = 3,
    NUS_FS_V3_PLAN_LAYOUT = 4
} nus_fs_v3_plan_result;

/*
 * Pure, non-destructive planner for a future self-describing v3 layout.
 * All LBAs are partition-relative. Directory capacity is an exact number
 * of fixed-size records; the journal reserves one header block plus at
 * least one payload block. No disk I/O or destructive authorization occurs.
 */
nus_fs_v3_plan_result nus_fs_v3_format_plan_create(
    uint64_t total_blocks, uint32_t block_size,
    uint64_t inode_table_blocks, uint64_t journal_blocks,
    uint64_t root_inode, nus_fs_v3_format_layout *layout_out);

nus_fs_v3_plan_result nus_fs_v3_format_layout_validate(
    const nus_fs_v3_format_layout *layout);

#endif
