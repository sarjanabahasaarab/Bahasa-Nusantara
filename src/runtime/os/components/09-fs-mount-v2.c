#include "09-fs-mount-v2.h"

nus_fs_mount_v2_result nus_fs_mount_metadata_v2(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table) {
    nus_fs_mount completed_mount;
    nus_fs_inode_v2_table completed_table;
    nus_fs_mount_result base_result;
    nus_fs_inode_v2_io_result inode_result;
    uint64_t table_bytes;
    if (device == 0 || layout == 0 || mount_output == 0 ||
        inode_table == 0 || inode_table->slots == 0 ||
        inode_table->capacity == 0u || inode_scratch == 0 ||
        device->block_size == 0u)
        return NUS_FS_MOUNT_V2_INVALID;

    base_result = nus_fs_mount_metadata(
        device, layout, bitmap_buffer, bitmap_capacity,
        mount_scratch, mount_scratch_capacity, &completed_mount);
    if (base_result != NUS_FS_MOUNT_OK)
        return NUS_FS_MOUNT_V2_BASE_MOUNT;

    if (completed_mount.superblock.inode_table_blocks >
        UINT64_MAX / device->block_size)
        return NUS_FS_MOUNT_V2_INVALID;
    table_bytes = completed_mount.superblock.inode_table_blocks *
                  device->block_size;
    if (table_bytes > (uint64_t)SIZE_MAX ||
        table_bytes > inode_scratch_capacity)
        return NUS_FS_MOUNT_V2_INVALID;

    completed_table = *inode_table;
    inode_result = nus_fs_inode_v2_table_load(
        device, completed_mount.superblock.inode_table_start,
        completed_mount.superblock.inode_table_blocks,
        completed_mount.superblock.root_inode, &completed_table,
        inode_scratch, inode_scratch_capacity);
    if (inode_result != NUS_FS_INODE_V2_IO_OK)
        return NUS_FS_MOUNT_V2_INODE_TABLE;

    *mount_output = completed_mount;
    *inode_table = completed_table;
    return NUS_FS_MOUNT_V2_OK;
}

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_journal(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint64_t journal_lba, uint64_t journal_blocks,
    uint8_t *journal_scratch, size_t journal_scratch_capacity,
    uint64_t *replayed_sequence,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table) {
    uint64_t completed_sequence = 0u;
    nus_fs_journal_result journal_result;

    if (device == 0 || layout == 0 || journal_scratch == 0 ||
        replayed_sequence == 0 || mount_output == 0 || inode_table == 0)
        return NUS_FS_MOUNT_V2_INVALID;

    journal_result = nus_fs_journal_recover(
        device, journal_lba, journal_blocks, journal_scratch,
        journal_scratch_capacity, &completed_sequence);
    if (journal_result != NUS_FS_JOURNAL_OK)
        return NUS_FS_MOUNT_V2_JOURNAL_RECOVERY;

    {
        nus_fs_mount completed_mount;
        nus_fs_inode_v2_table completed_table = *inode_table;
        nus_fs_mount_v2_result result = nus_fs_mount_metadata_v2(
            device, layout, bitmap_buffer, bitmap_capacity,
            mount_scratch, mount_scratch_capacity,
            inode_scratch, inode_scratch_capacity,
            &completed_mount, &completed_table);
        if (result != NUS_FS_MOUNT_V2_OK) return result;
        *mount_output = completed_mount;
        *inode_table = completed_table;
    }

    *replayed_sequence = completed_sequence;
    return NUS_FS_MOUNT_V2_OK;
}
