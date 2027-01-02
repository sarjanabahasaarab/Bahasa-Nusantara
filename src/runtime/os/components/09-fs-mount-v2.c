#include "09-fs-mount-v2.h"
#include <string.h>

#include <stdint.h>

static int fs_mount_buffers_overlap(const void *left, size_t left_size,
                                    const void *right, size_t right_size) {
    uintptr_t a = (uintptr_t)left;
    uintptr_t b = (uintptr_t)right;
    if (left_size > UINTPTR_MAX - a || right_size > UINTPTR_MAX - b)
        return 1;
    return a < b + right_size && b < a + left_size;
}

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

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_durable_journal(
    const nus_fs_journal_durable_device *durable, const nus_fs_layout *layout,
    uint64_t journal_lba, uint64_t journal_blocks,
    const nus_fs_journal_range *allowed_ranges, size_t allowed_range_count,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t *replayed_sequence,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table) {
    static const uint8_t batch_magic[8] = {
        'N','U','S','J','N','B','0','2'
    };
    const nus_block_device *device;
    nus_fs_journal_result journal_result;
    uint64_t completed_sequence = 0u;
    if (durable == 0 || durable->device == 0 || durable->flush == 0 ||
        layout == 0 || journal_payload_scratch == 0 ||
        journal_header_scratch == 0 || replayed_sequence == 0 ||
        mount_output == 0 || inode_table == 0)
        return NUS_FS_MOUNT_V2_INVALID;
    device = durable->device;
    if (device->block_size == 0u ||
        journal_header_capacity < (size_t)device->block_size)
        return NUS_FS_MOUNT_V2_INVALID;
    if (nus_block_device_read(device, journal_lba, 1u,
            journal_header_scratch, journal_header_capacity) != NUS_BLOCK_IO_OK)
        return NUS_FS_MOUNT_V2_JOURNAL_RECOVERY;

    if (memcmp(journal_header_scratch, batch_magic, sizeof(batch_magic)) == 0) {
        journal_result = nus_fs_journal_batch_recover_durable_scoped(
            durable, journal_lba, journal_blocks, allowed_ranges,
            allowed_range_count, journal_payload_scratch,
            journal_payload_capacity, journal_header_scratch,
            journal_header_capacity, &completed_sequence);
    } else {
        journal_result = nus_fs_journal_recover_durable(
            durable, journal_lba, journal_blocks, journal_header_scratch,
            journal_header_capacity, &completed_sequence);
    }
    if (journal_result != NUS_FS_JOURNAL_OK)
        return NUS_FS_MOUNT_V2_JOURNAL_RECOVERY;

    {
        nus_fs_mount completed_mount;
        nus_fs_inode_v2_table completed_table = *inode_table;
        nus_fs_mount_v2_result result = nus_fs_mount_metadata_v2(
            device, layout, bitmap_buffer, bitmap_capacity,
            mount_scratch, mount_scratch_capacity, inode_scratch,
            inode_scratch_capacity, &completed_mount, &completed_table);
        if (result != NUS_FS_MOUNT_V2_OK) return result;
        *mount_output = completed_mount;
        *inode_table = completed_table;
    }
    *replayed_sequence = completed_sequence;
    return NUS_FS_MOUNT_V2_OK;
}

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_directories(
    const nus_block_device *device, const nus_fs_layout *layout,
    uint64_t directory_lba, uint64_t directory_blocks,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories) {
    nus_fs_mount completed_mount;
    nus_fs_inode_v2_table completed_inodes;
    uint64_t blocks_read = 0u;
    if (device == 0 || layout == 0 || mount_output == 0 ||
        inode_table == 0 || inode_table->slots == 0 ||
        directories == 0 || directories->entries == 0 ||
        candidate_inode_slots == 0 ||
        candidate_inode_capacity < inode_table->capacity ||
        candidate_inode_capacity > SIZE_MAX / sizeof(*candidate_inode_slots) ||
        candidate_directory_entries == 0 ||
        candidate_directory_capacity < directories->capacity ||
        candidate_directory_capacity > SIZE_MAX / sizeof(*candidate_directory_entries) ||
        directory_scratch == 0)
        return NUS_FS_MOUNT_V2_INVALID;

    completed_inodes = *inode_table;
    completed_inodes.slots = candidate_inode_slots;
    {
        nus_fs_mount_v2_result result = nus_fs_mount_metadata_v2(
            device, layout, bitmap_buffer, bitmap_capacity,
            mount_scratch, mount_scratch_capacity, inode_scratch,
            inode_scratch_capacity, &completed_mount, &completed_inodes);
        if (result != NUS_FS_MOUNT_V2_OK) return result;
    }

    if (nus_fs_directory_records_v2_load(device, directory_lba,
            directory_blocks, &completed_inodes, directories,
            candidate_directory_entries, candidate_directory_capacity,
            directory_scratch, directory_scratch_capacity,
            &blocks_read) != NUS_FS_DIR_IO_OK)
        return NUS_FS_MOUNT_V2_DIRECTORY;

    memcpy(inode_table->slots, candidate_inode_slots,
           inode_table->capacity * sizeof(*candidate_inode_slots));
    inode_table->count = completed_inodes.count;
    *mount_output = completed_mount;
    return NUS_FS_MOUNT_V2_OK;
}

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_durable_journal_and_directories(
    const nus_fs_journal_durable_device *durable, const nus_fs_layout *layout,
    uint64_t journal_lba, uint64_t journal_blocks,
    const nus_fs_journal_range *allowed_ranges, size_t allowed_range_count,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t *replayed_sequence,
    uint64_t directory_lba, uint64_t directory_blocks,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories) {
    uint64_t completed_sequence = 0u;
    nus_fs_mount completed_mount;
    nus_fs_inode_v2_table completed_inodes;
    nus_fs_directory_table completed_directories;
    nus_fs_mount_v2_result result;

    if (durable == 0 || durable->device == 0 || durable->flush == 0 ||
        layout == 0 || replayed_sequence == 0 || mount_output == 0 ||
        inode_table == 0 || inode_table->slots == 0 ||
        inode_table->capacity == 0u ||
        inode_table->capacity > SIZE_MAX / sizeof(*inode_table->slots) ||
        directories == 0 || directories->entries == 0 ||
        directories->capacity == 0u ||
        directories->capacity > SIZE_MAX / sizeof(*directories->entries) ||
        candidate_inode_slots == 0 ||
        candidate_inode_capacity < inode_table->capacity ||
        candidate_directory_entries == 0 ||
        candidate_directory_capacity < directories->capacity ||
        fs_mount_buffers_overlap(inode_table->slots,
            inode_table->capacity * sizeof(*inode_table->slots),
            candidate_inode_slots,
            candidate_inode_capacity * sizeof(*candidate_inode_slots)) ||
        fs_mount_buffers_overlap(directories->entries,
            directories->capacity * sizeof(*directories->entries),
            candidate_directory_entries,
            candidate_directory_capacity * sizeof(*candidate_directory_entries)))
        return NUS_FS_MOUNT_V2_INVALID;

    /* Recovery is deliberately first: mount must never consume stale metadata
       while a committed multi-target transaction is waiting to be replayed. */
    {
        static const uint8_t batch_magic[8] = {
            'N','U','S','J','N','B','0','2'
        };
        nus_fs_journal_result journal_result;
        if (journal_payload_scratch == 0 || journal_header_scratch == 0 ||
            durable->device->block_size == 0u ||
            journal_header_capacity < (size_t)durable->device->block_size)
            return NUS_FS_MOUNT_V2_INVALID;
        if (nus_block_device_read(durable->device, journal_lba, 1u,
                journal_header_scratch, journal_header_capacity) != NUS_BLOCK_IO_OK)
            return NUS_FS_MOUNT_V2_JOURNAL_RECOVERY;
        if (memcmp(journal_header_scratch, batch_magic,
                   sizeof(batch_magic)) == 0) {
            journal_result = nus_fs_journal_batch_recover_durable_scoped(
                durable, journal_lba, journal_blocks, allowed_ranges,
                allowed_range_count, journal_payload_scratch,
                journal_payload_capacity, journal_header_scratch,
                journal_header_capacity, &completed_sequence);
        } else {
            journal_result = nus_fs_journal_recover_durable(
                durable, journal_lba, journal_blocks, journal_header_scratch,
                journal_header_capacity, &completed_sequence);
        }
        if (journal_result != NUS_FS_JOURNAL_OK)
            return NUS_FS_MOUNT_V2_JOURNAL_RECOVERY;
    }

    /* Work on caller-owned candidate storage. The directory-aware mount
       publishes neither inode slots nor directory entries until validation. */
    completed_inodes = *inode_table;
    completed_inodes.slots = candidate_inode_slots;
    completed_directories = *directories;
    completed_directories.entries = candidate_directory_entries;
    result = nus_fs_mount_metadata_v2_with_directories(
        durable->device, layout, directory_lba, directory_blocks,
        bitmap_buffer, bitmap_capacity, mount_scratch,
        mount_scratch_capacity, inode_scratch, inode_scratch_capacity,
        candidate_inode_slots, candidate_inode_capacity,
        directory_scratch, directory_scratch_capacity,
        candidate_directory_entries, candidate_directory_capacity,
        &completed_mount, &completed_inodes, &completed_directories);
    if (result != NUS_FS_MOUNT_V2_OK) return result;

    memcpy(inode_table->slots, candidate_inode_slots,
           inode_table->capacity * sizeof(*candidate_inode_slots));
    inode_table->count = completed_inodes.count;
    memcpy(directories->entries, candidate_directory_entries,
           directories->capacity * sizeof(*candidate_directory_entries));
    directories->count = completed_directories.count;
    *mount_output = completed_mount;
    *replayed_sequence = completed_sequence;
    return NUS_FS_MOUNT_V2_OK;
}

nus_fs_mount_v2_result nus_fs_mount_metadata_v2_with_superblock_directories(
    const nus_block_device *device, const nus_fs_layout *layout,
    const nus_fs_superblock_v2 *superblock,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *mount_scratch, size_t mount_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_mount *mount_output, nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories) {
    if (device == 0 || superblock == 0 ||
        nus_fs_superblock_v2_validate(superblock) != NUS_FS_SB_V2_OK ||
        superblock->directory_table_start == 0u ||
        superblock->directory_table_blocks == 0u ||
        device->total_blocks != superblock->total_blocks ||
        device->block_size != superblock->block_size)
        return NUS_FS_MOUNT_V2_INVALID;

    return nus_fs_mount_metadata_v2_with_directories(
        device, layout, superblock->directory_table_start,
        superblock->directory_table_blocks,
        bitmap_buffer, bitmap_capacity, mount_scratch,
        mount_scratch_capacity, inode_scratch, inode_scratch_capacity,
        candidate_inode_slots, candidate_inode_capacity,
        directory_scratch, directory_scratch_capacity,
        candidate_directory_entries, candidate_directory_capacity,
        mount_output, inode_table, directories);
}
