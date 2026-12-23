#include "09-fs-mount-v2-format.h"
#include "09-bitmap-persistence.h"

nus_fs_v2_mount_result nus_fs_mount_v2(
    const nus_block_device *device,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *scratch, size_t scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_v2_mount *mount_output,
    nus_fs_inode_v2_table *inode_table) {
    nus_fs_superblock_v2 sb;
    nus_fs_v2_mount completed;
    nus_fs_inode_v2_table completed_table;
    uint64_t bitmap_bytes64, bitmap_transfer_blocks, table_bytes64, block;
    size_t bitmap_bytes;
    if (device == 0 || device->read_blocks == 0 || device->block_size == 0u ||
        bitmap_buffer == 0 || scratch == 0 || inode_scratch == 0 ||
        mount_output == 0 || inode_table == 0 || inode_table->slots == 0 ||
        inode_table->capacity == 0u || scratch_capacity < device->block_size)
        return NUS_FS_V2_MOUNT_INVALID;
    if (nus_block_device_read(device, 0u, 1u, scratch, scratch_capacity)
        != NUS_BLOCK_IO_OK)
        return NUS_FS_V2_MOUNT_SUPERBLOCK_IO;
    if (nus_fs_superblock_v2_decode(scratch, device->block_size, &sb)
        != NUS_FS_SB_V2_OK)
        return NUS_FS_V2_MOUNT_FORMAT;
    if (sb.block_size != device->block_size || sb.total_blocks > device->total_blocks)
        return NUS_FS_V2_MOUNT_DEVICE_MISMATCH;

    bitmap_bytes64 = sb.total_blocks / 8u + ((sb.total_blocks % 8u) != 0u);
    if (bitmap_bytes64 > SIZE_MAX || bitmap_capacity < (size_t)bitmap_bytes64)
        return NUS_FS_V2_MOUNT_INVALID;
    bitmap_bytes = (size_t)bitmap_bytes64;
    bitmap_transfer_blocks = bitmap_bytes64 / sb.block_size +
        ((bitmap_bytes64 % sb.block_size) != 0u);
    if (bitmap_transfer_blocks == 0u ||
        bitmap_transfer_blocks > sb.bitmap_blocks ||
        bitmap_transfer_blocks > UINT64_MAX / sb.block_size ||
        bitmap_transfer_blocks * sb.block_size > scratch_capacity)
        return NUS_FS_V2_MOUNT_INVALID;
    if (nus_fs_block_bitmap_load(device, sb.bitmap_start, sb.total_blocks,
        bitmap_buffer, bitmap_capacity, scratch, scratch_capacity)
        != NUS_FS_BITMAP_IO_OK)
        return NUS_FS_V2_MOUNT_BITMAP_IO;

    /* All metadata blocks, including the superblock, must be reserved. */
    for (block = 0u; block < sb.data_start; ++block)
        if ((bitmap_buffer[(size_t)(block / 8u)] &
             (uint8_t)(1u << (block % 8u))) == 0u)
            return NUS_FS_V2_MOUNT_BITMAP_CORRUPT;
    if ((sb.total_blocks % 8u) != 0u) {
        uint8_t padding=(uint8_t)(0xFFu << (sb.total_blocks % 8u));
        if ((bitmap_buffer[bitmap_bytes - 1u] & padding) != padding)
            return NUS_FS_V2_MOUNT_BITMAP_CORRUPT;
    }

    /*
     * The bitmap was loaded from disk: do not call bitmap_init(), because it
     * clears caller memory. Bind the validated on-disk bits directly and
     * derive the allocator's accounting from those preserved bits.
     */
    completed.allocator.bitmap = bitmap_buffer;
    completed.allocator.bitmap_bytes = bitmap_capacity;
    completed.allocator.total_blocks = sb.total_blocks;
    completed.allocator.first_allocatable_block = sb.data_start;
    completed.allocator.allocated_count = 0u;
    for (block = 0u; block < sb.total_blocks; ++block)
        if ((bitmap_buffer[(size_t)(block / 8u)] &
             (uint8_t)(1u << (block % 8u))) != 0u)
            ++completed.allocator.allocated_count;

    if (sb.inode_table_blocks > UINT64_MAX / sb.block_size)
        return NUS_FS_V2_MOUNT_INVALID;
    table_bytes64=sb.inode_table_blocks * sb.block_size;
    if (table_bytes64 > SIZE_MAX || table_bytes64 > inode_scratch_capacity)
        return NUS_FS_V2_MOUNT_INVALID;
    completed_table=*inode_table;
    if (nus_fs_inode_v2_table_load(device,sb.inode_table_start,
        sb.inode_table_blocks,sb.root_inode,&completed_table,
        inode_scratch,inode_scratch_capacity) != NUS_FS_INODE_V2_IO_OK)
        return NUS_FS_V2_MOUNT_INODE_TABLE;
    completed.superblock=sb;
    completed.mounted=1;
    *mount_output=completed;
    *inode_table=completed_table;
    return NUS_FS_V2_MOUNT_OK;
}
