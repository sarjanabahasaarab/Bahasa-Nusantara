#include "09-directory-record-io.h"
#include <string.h>
#include "09-inode-table.h"

static nus_fs_directory_io_result io_result(nus_block_io_result r) {
    if (r == NUS_BLOCK_IO_OK) return NUS_FS_DIR_IO_OK;
    if (r == NUS_BLOCK_IO_RANGE) return NUS_FS_DIR_IO_RANGE;
    if (r == NUS_BLOCK_IO_BUFFER_SMALL) return NUS_FS_DIR_IO_BUFFER_SMALL;
    if (r == NUS_BLOCK_IO_INVALID) return NUS_FS_DIR_IO_INVALID;
    return NUS_FS_DIR_IO_DEVICE;
}

nus_fs_directory_io_result nus_fs_directory_records_store(
    const nus_block_device *device, uint64_t metadata_lba,
    const nus_fs_directory_table *directories,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_written) {
    uint64_t blocks;
    size_t bytes;
    size_t slot_count = 0u;
    if (device == 0 || directories == 0 || directories->entries == 0 ||
        directories->capacity == 0u || directories->count > directories->capacity ||
        buffer == 0 || blocks_written == 0 || device->block_size == 0u ||
        device->write_blocks == 0)
        return NUS_FS_DIR_IO_INVALID;
#if SIZE_MAX < UINT32_MAX
    if ((uint64_t)device->block_size > (uint64_t)SIZE_MAX)
        return NUS_FS_DIR_IO_BUFFER_SMALL;
#endif
    if (buffer_capacity < (size_t)device->block_size)
        return NUS_FS_DIR_IO_BUFFER_SMALL;
    blocks = (uint64_t)buffer_capacity / device->block_size;
    if (blocks == 0u || blocks > device->total_blocks ||
        metadata_lba >= device->total_blocks ||
        blocks > device->total_blocks - metadata_lba)
        return NUS_FS_DIR_IO_RANGE;
    bytes = (size_t)blocks * device->block_size;
    if (bytes % NUS_FS_DIRECTORY_RECORD_BYTES != 0u ||
        bytes / NUS_FS_DIRECTORY_RECORD_BYTES < directories->count)
        return NUS_FS_DIR_IO_BUFFER_SMALL;
    memset(buffer, 0, bytes);
    for (size_t i = 0u; i < directories->capacity; ++i) {
        const nus_fs_directory_entry *entry = &directories->entries[i];
        if (entry->occupied != 0 && entry->occupied != 1)
            return NUS_FS_DIR_IO_TABLE;
        if (!entry->occupied) continue;
        if (entry->parent_inode == 0u || entry->child_inode == 0u ||
            entry->name_length == 0u || entry->name_length > NUS_FS_NAME_MAX ||
            entry->name[entry->name_length] != '\0')
            return NUS_FS_DIR_IO_TABLE;
        if (nus_fs_directory_record_encode(entry->parent_inode,
                entry->child_inode, entry->name, entry->name_length,
                buffer + slot_count * NUS_FS_DIRECTORY_RECORD_BYTES,
                bytes - slot_count * NUS_FS_DIRECTORY_RECORD_BYTES) !=
                NUS_FS_DIR_RECORD_OK)
            return NUS_FS_DIR_IO_TABLE;
        ++slot_count;
    }
    if (slot_count != directories->count) return NUS_FS_DIR_IO_TABLE;
    {
        nus_block_io_result r = nus_block_device_write(device, metadata_lba,
            blocks, buffer, bytes);
        if (r != NUS_BLOCK_IO_OK) return io_result(r);
    }
    *blocks_written = blocks;
    return NUS_FS_DIR_IO_OK;
}

nus_fs_directory_io_result nus_fs_directory_records_load(
    const nus_block_device *device, uint64_t metadata_lba,
    uint64_t metadata_blocks, const nus_fs_inode_table *inodes,
    nus_fs_directory_table *directories,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_read) {
    uint64_t bytes64;
    nus_block_io_result r;
    nus_fs_directory_record_result decoded;
    if (device == 0 || inodes == 0 || directories == 0 ||
        directories->entries == 0 || buffer == 0 || blocks_read == 0 ||
        device->block_size == 0u || device->read_blocks == 0 ||
        metadata_blocks == 0u)
        return NUS_FS_DIR_IO_INVALID;
    if (metadata_lba >= device->total_blocks ||
        metadata_blocks > device->total_blocks - metadata_lba)
        return NUS_FS_DIR_IO_RANGE;
    if (metadata_blocks > (uint64_t)(SIZE_MAX / device->block_size))
        return NUS_FS_DIR_IO_BUFFER_SMALL;
    bytes64 = metadata_blocks * (uint64_t)device->block_size;
    if (bytes64 > buffer_capacity || bytes64 > SIZE_MAX ||
        bytes64 % NUS_FS_DIRECTORY_RECORD_BYTES != 0u)
        return NUS_FS_DIR_IO_BUFFER_SMALL;
    r = nus_block_device_read(device, metadata_lba, metadata_blocks,
                              buffer, (size_t)bytes64);
    if (r != NUS_BLOCK_IO_OK) return io_result(r);
    decoded = nus_fs_directory_record_load(buffer, (size_t)bytes64,
                                            inodes, directories);
    if (decoded != NUS_FS_DIR_RECORD_OK) return NUS_FS_DIR_IO_CORRUPT;
    *blocks_read = metadata_blocks;
    return NUS_FS_DIR_IO_OK;
}

nus_fs_directory_io_result nus_fs_directory_records_load_v2(
    const nus_block_device *device, uint64_t metadata_lba,
    uint64_t metadata_blocks, const nus_fs_inode_v2_table *inodes,
    nus_fs_inode_slot *adapter_slots, size_t adapter_capacity,
    nus_fs_directory_table *directories,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_read) {
    nus_fs_inode_table adapter;
    if (inodes == 0 || inodes->slots == 0 || adapter_slots == 0 ||
        adapter_capacity < inodes->capacity || directories == 0)
        return NUS_FS_DIR_IO_INVALID;
    if (nus_fs_inode_table_init(&adapter, adapter_slots, adapter_capacity) !=
        NUS_FS_INODE_OK)
        return NUS_FS_DIR_IO_INVALID;
    for (size_t i = 0u; i < inodes->capacity; ++i) {
        const nus_fs_inode_v2_slot *slot = &inodes->slots[i];
        if (slot->occupied != 0 && slot->occupied != 1)
            return NUS_FS_DIR_IO_TABLE;
        if (!slot->occupied) continue;
        if (nus_fs_inode_table_insert(&adapter, &slot->inode.metadata) !=
            NUS_FS_INODE_OK)
            return NUS_FS_DIR_IO_TABLE;
    }
    if (adapter.count != inodes->count) return NUS_FS_DIR_IO_TABLE;
    return nus_fs_directory_records_load(device, metadata_lba,
        metadata_blocks, &adapter, directories, buffer, buffer_capacity,
        blocks_read);
}
