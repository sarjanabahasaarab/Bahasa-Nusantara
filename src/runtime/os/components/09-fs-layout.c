#include "09-fs-layout.h"

static int extent_valid(uint64_t start, uint64_t count, uint64_t limit) {
    return count != 0u && start < limit && count <= limit - start;
}

static int overlaps(uint64_t a_start, uint64_t a_count,
                    uint64_t b_start, uint64_t b_count) {
    /* Callers validate extents first, so additions cannot overflow. */
    return a_start < b_start + b_count && b_start < a_start + a_count;
}

nus_fs_layout_result nus_fs_layout_validate(
    const nus_block_device *device,
    const nus_fs_superblock *sb,
    const nus_fs_layout *layout) {
    uint64_t bitmap_bytes, required_bitmap_blocks;
    uint64_t inode_start, inode_blocks, data_start, total_blocks;

    if (device == 0 || sb == 0 || layout == 0)
        return NUS_FS_LAYOUT_INVALID;
    if (device->block_size == 0u || device->total_blocks == 0u ||
        nus_fs_superblock_validate(sb) != NUS_FS_SB_OK)
        return NUS_FS_LAYOUT_INVALID;
    if (sb->block_size != device->block_size ||
        sb->total_blocks > device->total_blocks)
        return NUS_FS_LAYOUT_DEVICE_MISMATCH;

    total_blocks = sb->total_blocks;
    inode_start = sb->inode_table_start;
    inode_blocks = sb->inode_table_blocks;
    data_start = sb->data_start;

    if (layout->superblock_lba >= total_blocks)
        return NUS_FS_LAYOUT_OUT_OF_RANGE;
    if (!extent_valid(inode_start, inode_blocks, total_blocks) ||
        data_start >= total_blocks)
        return NUS_FS_LAYOUT_OUT_OF_RANGE;

    bitmap_bytes = total_blocks / 8u + ((total_blocks % 8u) != 0u);
    required_bitmap_blocks = bitmap_bytes / sb->block_size +
        ((bitmap_bytes % sb->block_size) != 0u);
    if (required_bitmap_blocks == 0u ||
        layout->bitmap_blocks < required_bitmap_blocks)
        return NUS_FS_LAYOUT_BITMAP_CAPACITY;
    if (!extent_valid(layout->bitmap_lba, layout->bitmap_blocks, total_blocks))
        return NUS_FS_LAYOUT_OUT_OF_RANGE;

    if (layout->bitmap_lba + layout->bitmap_blocks > data_start)
        return NUS_FS_LAYOUT_OUT_OF_RANGE;
    if (overlaps(layout->superblock_lba, 1u,
                 layout->bitmap_lba, layout->bitmap_blocks) ||
        overlaps(layout->superblock_lba, 1u, inode_start, inode_blocks) ||
        overlaps(layout->superblock_lba, 1u, data_start,
                 total_blocks - data_start) ||
        overlaps(layout->bitmap_lba, layout->bitmap_blocks,
                 inode_start, inode_blocks) ||
        overlaps(layout->bitmap_lba, layout->bitmap_blocks,
                 data_start, total_blocks - data_start))
        return NUS_FS_LAYOUT_OVERLAP;
    return NUS_FS_LAYOUT_OK;
}
