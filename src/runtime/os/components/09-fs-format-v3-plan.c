#include "09-fs-format-v3-plan.h"
#include <stddef.h>
#include <stdint.h>

static uint32_t gcd_u32(uint32_t a, uint32_t b) {
    while (b != 0u) {
        uint32_t remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

nus_fs_v3_plan_result nus_fs_v3_format_layout_validate(
    const nus_fs_v3_format_layout *p) {
    uint64_t expected_bitmap_bytes, expected_bitmap_blocks;
    uint64_t expected_directory_blocks, directory_bytes;
    uint64_t cursor;

    if (p == 0) return NUS_FS_V3_PLAN_INVALID;
    if (p->layout_version != NUS_FS_V3_LAYOUT_VERSION ||
        p->block_size < 512u || p->block_size > 65536u ||
        (p->block_size & (p->block_size - 1u)) != 0u ||
        p->root_inode == 0u || p->inode_table_blocks == 0u ||
        p->journal_blocks < NUS_FS_V3_JOURNAL_MIN_BLOCKS)
        return NUS_FS_V3_PLAN_INVALID;
    if (p->total_blocks < 4u) return NUS_FS_V3_PLAN_TOO_SMALL;

    expected_bitmap_bytes = p->total_blocks / 8u +
        ((p->total_blocks % 8u) != 0u);
    expected_bitmap_blocks = expected_bitmap_bytes / p->block_size +
        ((expected_bitmap_bytes % p->block_size) != 0u);
    expected_directory_blocks = NUS_FS_V3_DIRECTORY_RECORD_BYTES /
        gcd_u32(p->block_size, NUS_FS_V3_DIRECTORY_RECORD_BYTES);

    if (expected_bitmap_blocks == 0u ||
        expected_bitmap_blocks > UINT64_MAX / p->block_size / 8u)
        return NUS_FS_V3_PLAN_OVERFLOW;
    if (expected_directory_blocks == 0u ||
        expected_directory_blocks > UINT64_MAX / p->block_size)
        return NUS_FS_V3_PLAN_OVERFLOW;
    directory_bytes = expected_directory_blocks * (uint64_t)p->block_size;

    if (p->bitmap_start != 1u ||
        p->bitmap_bytes != expected_bitmap_bytes ||
        p->bitmap_blocks != expected_bitmap_blocks ||
        p->directory_blocks != expected_directory_blocks ||
        directory_bytes % NUS_FS_V3_DIRECTORY_RECORD_BYTES != 0u ||
        p->directory_capacity !=
            directory_bytes / NUS_FS_V3_DIRECTORY_RECORD_BYTES)
        return NUS_FS_V3_PLAN_LAYOUT;

    cursor = 1u;
    if (p->bitmap_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_OVERFLOW;
    cursor += p->bitmap_blocks;
    if (p->inode_table_start != cursor ||
        p->inode_table_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_LAYOUT;
    if (p->inode_table_blocks > UINT64_MAX / p->block_size)
        return NUS_FS_V3_PLAN_OVERFLOW;
    if (p->inode_table_blocks * (uint64_t)p->block_size < 80u)
        return NUS_FS_V3_PLAN_TOO_SMALL;
    cursor += p->inode_table_blocks;

    if (p->directory_start != cursor ||
        p->directory_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_LAYOUT;
    cursor += p->directory_blocks;

    if (p->journal_start != cursor ||
        p->journal_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_LAYOUT;
    cursor += p->journal_blocks;

    if (p->data_start != cursor || cursor >= p->total_blocks)
        return NUS_FS_V3_PLAN_TOO_SMALL;
    return NUS_FS_V3_PLAN_OK;
}

nus_fs_v3_plan_result nus_fs_v3_format_plan_create(
    uint64_t total_blocks, uint32_t block_size,
    uint64_t inode_table_blocks, uint64_t journal_blocks,
    uint64_t root_inode, nus_fs_v3_format_layout *layout_out) {
    nus_fs_v3_format_layout candidate;
    uint64_t cursor, directory_gcd, directory_blocks, directory_bytes;

    if (layout_out == 0 || root_inode == 0u ||
        inode_table_blocks == 0u ||
        journal_blocks < NUS_FS_V3_JOURNAL_MIN_BLOCKS)
        return NUS_FS_V3_PLAN_INVALID;
    if (block_size < 512u || block_size > 65536u ||
        (block_size & (block_size - 1u)) != 0u)
        return NUS_FS_V3_PLAN_INVALID;
    if (total_blocks < 4u) return NUS_FS_V3_PLAN_TOO_SMALL;

    candidate.layout_version = NUS_FS_V3_LAYOUT_VERSION;
    candidate.block_size = block_size;
    candidate.total_blocks = total_blocks;
    candidate.root_inode = root_inode;
    candidate.bitmap_start = 1u;
    candidate.bitmap_bytes = total_blocks / 8u +
        ((total_blocks % 8u) != 0u);
    candidate.bitmap_blocks = candidate.bitmap_bytes / block_size +
        ((candidate.bitmap_bytes % block_size) != 0u);

    if (candidate.bitmap_blocks == 0u ||
        candidate.bitmap_blocks > UINT64_MAX / block_size / 8u)
        return NUS_FS_V3_PLAN_OVERFLOW;
    cursor = candidate.bitmap_start;
    if (candidate.bitmap_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_OVERFLOW;
    cursor += candidate.bitmap_blocks;

    candidate.inode_table_start = cursor;
    candidate.inode_table_blocks = inode_table_blocks;
    if (inode_table_blocks > UINT64_MAX / block_size)
        return NUS_FS_V3_PLAN_OVERFLOW;
    if (inode_table_blocks * (uint64_t)block_size < 80u)
        return NUS_FS_V3_PLAN_TOO_SMALL;
    if (inode_table_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_OVERFLOW;
    cursor += inode_table_blocks;

    directory_gcd = gcd_u32(block_size, NUS_FS_V3_DIRECTORY_RECORD_BYTES);
    directory_blocks = NUS_FS_V3_DIRECTORY_RECORD_BYTES / directory_gcd;
    if (directory_blocks == 0u ||
        directory_blocks > UINT64_MAX / block_size)
        return NUS_FS_V3_PLAN_OVERFLOW;
    directory_bytes = directory_blocks * (uint64_t)block_size;
    if (directory_bytes % NUS_FS_V3_DIRECTORY_RECORD_BYTES != 0u)
        return NUS_FS_V3_PLAN_LAYOUT;
    candidate.directory_start = cursor;
    candidate.directory_blocks = directory_blocks;
    candidate.directory_capacity =
        directory_bytes / NUS_FS_V3_DIRECTORY_RECORD_BYTES;
    if (directory_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_OVERFLOW;
    cursor += directory_blocks;

    candidate.journal_start = cursor;
    candidate.journal_blocks = journal_blocks;
    if (journal_blocks > UINT64_MAX - cursor)
        return NUS_FS_V3_PLAN_OVERFLOW;
    cursor += journal_blocks;
    candidate.data_start = cursor;

    {
        nus_fs_v3_plan_result result =
            nus_fs_v3_format_layout_validate(&candidate);
        if (result != NUS_FS_V3_PLAN_OK) return result;
    }
    *layout_out = candidate;
    return NUS_FS_V3_PLAN_OK;
}
