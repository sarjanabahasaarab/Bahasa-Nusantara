#include "09-fs-format-v2-plan.h"
#include <stddef.h>
#include <stdint.h>

nus_fs_v2_format_plan_result nus_fs_v2_format_plan_create(
    uint64_t total_blocks,
    uint32_t block_size,
    uint64_t inode_table_blocks,
    uint64_t root_inode,
    nus_fs_superblock_v2 *out,
    uint64_t *bitmap_bytes_out) {
    nus_fs_superblock_v2 candidate;
    uint64_t bitmap_bytes, bitmap_blocks, inode_start, data_start;
    uint64_t inode_table_bytes;

    if (out == 0 || bitmap_bytes_out == 0 || root_inode == 0u ||
        inode_table_blocks == 0u)
        return NUS_FS_V2_FORMAT_PLAN_INVALID;
    if (block_size < 512u || block_size > 65536u ||
        (block_size & (block_size - 1u)) != 0u)
        return NUS_FS_V2_FORMAT_PLAN_INVALID;
    if (total_blocks < 4u) return NUS_FS_V2_FORMAT_PLAN_TOO_SMALL;

    /* ceil(total_blocks / 8), expressed without an overflowing +7. */
    bitmap_bytes = total_blocks / 8u + ((total_blocks % 8u) != 0u);
    bitmap_blocks = bitmap_bytes / block_size +
        ((bitmap_bytes % block_size) != 0u);
    if (bitmap_blocks == 0u || bitmap_blocks > UINT64_MAX - 1u ||
        bitmap_blocks > UINT64_MAX / block_size / 8u)
        return NUS_FS_V2_FORMAT_PLAN_OVERFLOW;
    inode_start = 1u + bitmap_blocks;
    if (inode_table_blocks > UINT64_MAX - inode_start)
        return NUS_FS_V2_FORMAT_PLAN_OVERFLOW;
    data_start = inode_start + inode_table_blocks;
    if (inode_table_blocks > UINT64_MAX / block_size)
        return NUS_FS_V2_FORMAT_PLAN_OVERFLOW;
    inode_table_bytes = inode_table_blocks * (uint64_t)block_size;
    if (inode_table_bytes / NUS_FS_INODE_V2_RECORD_BYTES == 0u)
        return NUS_FS_V2_FORMAT_PLAN_TOO_SMALL;
    if (data_start >= total_blocks)
        return NUS_FS_V2_FORMAT_PLAN_TOO_SMALL;

    candidate.format_version = NUS_FS_SUPERBLOCK_V2_VERSION;
    candidate.superblock_bytes = NUS_FS_SUPERBLOCK_V2_BYTES;
    candidate.block_size = block_size;
    candidate.inode_record_version = 2u;
    candidate.inode_record_bytes = NUS_FS_INODE_V2_RECORD_BYTES;
    candidate.extent_record_version = 1u;
    candidate.extent_record_bytes = NUS_FS_EXTENT_V1_RECORD_BYTES;
    candidate.total_blocks = total_blocks;
    candidate.bitmap_start = 1u;
    candidate.bitmap_blocks = bitmap_blocks;
    candidate.inode_table_start = inode_start;
    candidate.inode_table_blocks = inode_table_blocks;
    candidate.data_start = data_start;
    candidate.root_inode = root_inode;
    candidate.feature_flags = 0u;

    if (nus_fs_superblock_v2_validate(&candidate) != NUS_FS_SB_V2_OK)
        return NUS_FS_V2_FORMAT_PLAN_LAYOUT;

    *out = candidate;
    *bitmap_bytes_out = bitmap_bytes;
    return NUS_FS_V2_FORMAT_PLAN_OK;
}
