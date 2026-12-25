#include "09-fs-mount-v3.h"
#include "09-bitmap-persistence.h"
#include <string.h>

static int validate_inode_extents(
    const nus_fs_inode_v2_table *table,
    const nus_fs_v3_format_layout *layout,
    const uint8_t *bitmap) {
    if (table == 0 || table->slots == 0 || bitmap == 0) return 0;
    for (size_t i = 0u; i < table->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &table->slots[i];
        uint64_t start, count, end;
        if (!slot->occupied) continue;
        start = slot->inode.extent_map_lba;
        count = slot->inode.extent_map_blocks;
        if (count == 0u) continue;
        if (start < layout->data_start || start >= layout->total_blocks ||
            count > layout->total_blocks - start) return 0;
        end = start + count;
        for (uint64_t block = start; block < end; ++block) {
            if ((bitmap[(size_t)(block / 8u)] &
                 (uint8_t)(1u << (block % 8u))) == 0u) return 0;
        }
        for (size_t j = 0u; j < i; ++j) {
            const nus_fs_inode_v2_slot *prior = &table->slots[j];
            uint64_t prior_start, prior_count;
            if (!prior->occupied) continue;
            prior_start = prior->inode.extent_map_lba;
            prior_count = prior->inode.extent_map_blocks;
            if (prior_count != 0u &&
                start < prior_start + prior_count && prior_start < end)
                return 0;
        }
    }
    return 1;
}

nus_fs_v3_mount_result nus_fs_mount_v3_durable(
    const nus_fs_journal_durable_device *durable,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *io_scratch, size_t io_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_v3_mount *mount_output,
    nus_fs_inode_v2_table *inode_table,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    uint64_t *replayed_sequence) {
    const nus_block_device *device;
    nus_fs_v3_format_layout layout;
    nus_fs_v3_mount completed_mount;
    nus_fs_inode_v2_table completed_inodes;
    nus_fs_journal_range allowed[4];
    uint64_t completed_sequence = 0u;
    uint64_t bitmap_transfer_blocks, bitmap_transfer_bytes;
    uint64_t inode_bytes, directory_bytes, journal_payload_bytes;
    uint64_t block;
    size_t bitmap_bytes;
    nus_fs_directory_io_result directory_result;

    if (durable == 0 || durable->device == 0 || durable->flush == 0 ||
        journal_payload_scratch == 0 || journal_header_scratch == 0 ||
        bitmap_buffer == 0 || io_scratch == 0 || inode_scratch == 0 ||
        directory_scratch == 0 || mount_output == 0 ||
        inode_table == 0 || inode_table->slots == 0 ||
        inode_table->capacity == 0u || candidate_inode_slots == 0 ||
        candidate_inode_slots == inode_table->slots ||
        candidate_inode_capacity < inode_table->capacity ||
        directories == 0 || directories->entries == 0 ||
        directories->capacity == 0u || directories->count > directories->capacity ||
        candidate_directory_entries == 0 ||
        candidate_directory_entries == directories->entries ||
        candidate_directory_capacity < directories->capacity ||
        replayed_sequence == 0)
        return NUS_FS_V3_MOUNT_INVALID;

    device = durable->device;
    if (device->block_size < NUS_FS_SUPERBLOCK_V3_BYTES ||
        device->total_blocks == 0u ||
        io_scratch_capacity < device->block_size ||
        journal_header_capacity < device->block_size)
        return NUS_FS_V3_MOUNT_INVALID;

    if (nus_block_device_read(device, 0u, 1u, io_scratch,
                              io_scratch_capacity) != NUS_BLOCK_IO_OK)
        return NUS_FS_V3_MOUNT_SUPERBLOCK_IO;
    if (nus_fs_superblock_v3_decode(io_scratch, device->block_size,
                                    &layout) != NUS_FS_SB_V3_OK)
        return NUS_FS_V3_MOUNT_SUPERBLOCK_FORMAT;
    if (layout.block_size != device->block_size ||
        layout.total_blocks != device->total_blocks)
        return NUS_FS_V3_MOUNT_DEVICE_MISMATCH;

    if (layout.bitmap_bytes > SIZE_MAX ||
        bitmap_capacity < (size_t)layout.bitmap_bytes ||
        layout.bitmap_blocks > UINT64_MAX / layout.block_size ||
        layout.inode_table_blocks > UINT64_MAX / layout.block_size ||
        layout.directory_blocks > UINT64_MAX / layout.block_size ||
        layout.journal_blocks - 1u > UINT64_MAX / layout.block_size)
        return NUS_FS_V3_MOUNT_INVALID;
    bitmap_bytes = (size_t)layout.bitmap_bytes;
    bitmap_transfer_blocks = layout.bitmap_bytes / layout.block_size +
        ((layout.bitmap_bytes % layout.block_size) != 0u);
    if (bitmap_transfer_blocks > UINT64_MAX / layout.block_size)
        return NUS_FS_V3_MOUNT_INVALID;
    bitmap_transfer_bytes = bitmap_transfer_blocks * layout.block_size;
    inode_bytes = layout.inode_table_blocks * (uint64_t)layout.block_size;
    directory_bytes = layout.directory_blocks * (uint64_t)layout.block_size;
    journal_payload_bytes =
        (layout.journal_blocks - 1u) * (uint64_t)layout.block_size;
    if (bitmap_transfer_bytes > io_scratch_capacity ||
        inode_bytes > inode_scratch_capacity || inode_bytes > SIZE_MAX ||
        directory_bytes > directory_scratch_capacity ||
        directory_bytes > SIZE_MAX ||
        journal_payload_bytes > journal_payload_capacity ||
        journal_payload_bytes > SIZE_MAX ||
        layout.directory_capacity > directories->capacity)
        return NUS_FS_V3_MOUNT_INVALID;
    if (inode_bytes / NUS_FS_INODE_V2_RECORD_BYTES >
        inode_table->capacity)
        return NUS_FS_V3_MOUNT_INODE_TABLE;

    allowed[0] = (nus_fs_journal_range){
        layout.bitmap_start, layout.bitmap_blocks};
    allowed[1] = (nus_fs_journal_range){
        layout.inode_table_start, layout.inode_table_blocks};
    allowed[2] = (nus_fs_journal_range){
        layout.directory_start, layout.directory_blocks};
    allowed[3] = (nus_fs_journal_range){
        layout.data_start, layout.total_blocks - layout.data_start};

    if (nus_fs_journal_batch_recover_durable_scoped(
            durable, layout.journal_start, layout.journal_blocks,
            allowed, 4u, journal_payload_scratch, journal_payload_capacity,
            journal_header_scratch, journal_header_capacity,
            &completed_sequence) != NUS_FS_JOURNAL_OK)
        return NUS_FS_V3_MOUNT_JOURNAL_RECOVERY;

    if (nus_fs_block_bitmap_load(device, layout.bitmap_start,
            layout.total_blocks, bitmap_buffer, bitmap_capacity,
            io_scratch, io_scratch_capacity) != NUS_FS_BITMAP_IO_OK)
        return NUS_FS_V3_MOUNT_BITMAP_IO;

    for (block = 0u; block < layout.data_start; ++block) {
        if ((bitmap_buffer[(size_t)(block / 8u)] &
             (uint8_t)(1u << (block % 8u))) == 0u)
            return NUS_FS_V3_MOUNT_BITMAP_CORRUPT;
    }
    if ((layout.total_blocks % 8u) != 0u) {
        uint8_t padding = (uint8_t)(0xFFu << (layout.total_blocks % 8u));
        if ((bitmap_buffer[bitmap_bytes - 1u] & padding) != padding)
            return NUS_FS_V3_MOUNT_BITMAP_CORRUPT;
    }

    completed_inodes.slots = candidate_inode_slots;
    completed_inodes.capacity = inode_table->capacity;
    completed_inodes.count = 0u;
    if (nus_fs_inode_v2_table_load(device, layout.inode_table_start,
            layout.inode_table_blocks, layout.root_inode, &completed_inodes,
            inode_scratch, inode_scratch_capacity) != NUS_FS_INODE_V2_IO_OK)
        return NUS_FS_V3_MOUNT_INODE_TABLE;
    if (!validate_inode_extents(&completed_inodes, &layout, bitmap_buffer))
        return NUS_FS_V3_MOUNT_INODE_EXTENT;

    directory_result = nus_fs_directory_records_v2_load(
        device, layout.directory_start, layout.directory_blocks,
        &completed_inodes, directories, candidate_directory_entries,
        candidate_directory_capacity, directory_scratch,
        directory_scratch_capacity, &block);
    if (directory_result != NUS_FS_DIR_IO_OK)
        return NUS_FS_V3_MOUNT_DIRECTORY;

    completed_mount.mounted = 1;
    completed_mount.layout = layout;
    completed_mount.allocator.bitmap = bitmap_buffer;
    completed_mount.allocator.bitmap_bytes = bitmap_capacity;
    completed_mount.allocator.total_blocks = layout.total_blocks;
    completed_mount.allocator.first_allocatable_block = layout.data_start;
    completed_mount.allocator.allocated_count = 0u;
    for (block = 0u; block < layout.total_blocks; ++block) {
        if ((bitmap_buffer[(size_t)(block / 8u)] &
             (uint8_t)(1u << (block % 8u))) != 0u)
            ++completed_mount.allocator.allocated_count;
    }

    memcpy(inode_table->slots, completed_inodes.slots,
           inode_table->capacity * sizeof(*inode_table->slots));
    inode_table->count = completed_inodes.count;
    *mount_output = completed_mount;
    *replayed_sequence = completed_sequence;
    return NUS_FS_V3_MOUNT_OK;
}
