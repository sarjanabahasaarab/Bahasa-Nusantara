#include "09-fs-mount.h"
#include "09-bitmap-persistence.h"
#include <limits.h>

static int bitmap_has_reserved_blocks(const uint8_t *bitmap,
                                      uint64_t total_blocks,
                                      uint64_t reserved_blocks) {
    uint64_t block;
    size_t bytes = (size_t)(total_blocks / 8u +
                            ((total_blocks % 8u) != 0u));
    for (block = 0u; block < reserved_blocks; ++block) {
        if ((bitmap[(size_t)(block / 8u)] &
             (uint8_t)(1u << (unsigned)(block % 8u))) == 0u)
            return 0;
    }
    if ((total_blocks % 8u) != 0u) {
        unsigned valid = (unsigned)(total_blocks % 8u);
        uint8_t padding_mask = (uint8_t)(0xFFu << valid);
        if ((bitmap[bytes - 1u] & padding_mask) != padding_mask)
            return 0;
    }
    return 1;
}

static uint64_t count_allocated(const uint8_t *bitmap, uint64_t total_blocks) {
    uint64_t block, count = 0u;
    for (block = 0u; block < total_blocks; ++block) {
        if ((bitmap[(size_t)(block / 8u)] &
             (uint8_t)(1u << (unsigned)(block % 8u))) != 0u)
            ++count;
    }
    return count;
}

nus_fs_mount_result nus_fs_mount_metadata(
    const nus_block_device *device,
    const nus_fs_layout *layout,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *scratch_buffer, size_t scratch_capacity,
    nus_fs_mount *mount_output) {
    nus_fs_superblock superblock;
    nus_fs_block_bitmap allocator;
    nus_fs_mount completed;
    nus_fs_superblock_io_result sb_result;
    nus_fs_bitmap_io_result bitmap_result;
    uint64_t bitmap_bytes;

    if (device == 0 || layout == 0 || bitmap_buffer == 0 ||
        scratch_buffer == 0 || mount_output == 0 ||
        device->block_size == 0u || device->total_blocks == 0u)
        return NUS_FS_MOUNT_INVALID;

    sb_result = nus_fs_superblock_read(
        device, layout->superblock_lba, scratch_buffer, scratch_capacity,
        &superblock);
    if (sb_result != NUS_FS_SB_IO_OK)
        return NUS_FS_MOUNT_SUPERBLOCK;

    if (nus_fs_layout_validate(device, &superblock, layout) !=
        NUS_FS_LAYOUT_OK)
        return NUS_FS_MOUNT_LAYOUT;

    bitmap_bytes = superblock.total_blocks / 8u +
                   ((superblock.total_blocks % 8u) != 0u);
    if (bitmap_bytes > (uint64_t)SIZE_MAX ||
        bitmap_capacity < (size_t)bitmap_bytes)
        return NUS_FS_MOUNT_INVALID;

    bitmap_result = nus_fs_block_bitmap_load(
        device, layout->bitmap_lba, superblock.total_blocks,
        bitmap_buffer, bitmap_capacity, scratch_buffer, scratch_capacity);
    if (bitmap_result != NUS_FS_BITMAP_IO_OK)
        return NUS_FS_MOUNT_BITMAP_IO;

    if (!bitmap_has_reserved_blocks(bitmap_buffer, superblock.total_blocks,
                                    superblock.data_start))
        return NUS_FS_MOUNT_BITMAP_CORRUPT;

    allocator.bitmap = bitmap_buffer;
    allocator.bitmap_bytes = bitmap_capacity;
    allocator.total_blocks = superblock.total_blocks;
    allocator.first_allocatable_block = superblock.data_start;
    allocator.allocated_count = count_allocated(
        bitmap_buffer, superblock.total_blocks);

    completed.mounted = 1;
    completed.superblock = superblock;
    completed.layout = *layout;
    completed.allocator = allocator;
    *mount_output = completed;
    return NUS_FS_MOUNT_OK;
}
