#include "09-inode-v2-table-io.h"
#include <string.h>

nus_fs_inode_v2_io_result nus_fs_inode_v2_table_load(
    const nus_block_device *device, uint64_t table_lba, uint64_t table_blocks,
    uint64_t root_inode, nus_fs_inode_v2_table *table,
    uint8_t *scratch, size_t scratch_capacity) {
    uint64_t bytes64, records64, i;
    size_t count, used = 0u;
    int root_seen = 0;
    if (device == 0 || table == 0 || table->slots == 0 ||
        table->capacity == 0u || scratch == 0 || root_inode == 0u ||
        table_blocks == 0u || device->block_size == 0u)
        return NUS_FS_INODE_V2_IO_INVALID;
    if (table_lba >= device->total_blocks ||
        table_blocks > device->total_blocks - table_lba)
        return NUS_FS_INODE_V2_IO_RANGE;
    if (table_blocks > UINT64_MAX / device->block_size)
        return NUS_FS_INODE_V2_IO_RANGE;
    bytes64 = table_blocks * device->block_size;
    records64 = bytes64 / NUS_FS_INODE_V2_RECORD_BYTES;
    if (bytes64 > SIZE_MAX || bytes64 > scratch_capacity)
        return NUS_FS_INODE_V2_IO_BUFFER_SMALL;
    if (records64 > SIZE_MAX || records64 > table->capacity)
        return NUS_FS_INODE_V2_IO_TABLE_FULL;
    if (nus_block_device_read(device, table_lba, table_blocks,
                              scratch, scratch_capacity) != NUS_BLOCK_IO_OK)
        return NUS_FS_INODE_V2_IO_DEVICE;

    count = (size_t)records64;
    /* Validate the complete image before touching caller-owned live slots. */
    for (i = 0u; i < records64; ++i) {
        nus_fs_inode_v2 current;
        nus_fs_inode_v2_result decoded = nus_fs_inode_v2_decode(
            scratch + (size_t)i * NUS_FS_INODE_V2_RECORD_BYTES,
            NUS_FS_INODE_V2_RECORD_BYTES, &current);
        size_t j;
        if (decoded != NUS_FS_INODE_V2_OK)
            return NUS_FS_INODE_V2_IO_CORRUPT;
        if (current.metadata.inode_number == 0u) continue;
        for (j = 0u; j < (size_t)i; ++j) {
            nus_fs_inode_v2 prior;
            if (nus_fs_inode_v2_decode(
                    scratch + j * NUS_FS_INODE_V2_RECORD_BYTES,
                    NUS_FS_INODE_V2_RECORD_BYTES, &prior) != NUS_FS_INODE_V2_OK)
                return NUS_FS_INODE_V2_IO_CORRUPT;
            if (prior.metadata.inode_number != 0u &&
                prior.metadata.inode_number == current.metadata.inode_number)
                return NUS_FS_INODE_V2_IO_DUPLICATE;
        }
        if (current.metadata.inode_number == root_inode &&
            current.metadata.type == NUS_FS_NODE_DIRECTORY) root_seen = 1;
        ++used;
    }
    if (!root_seen) return NUS_FS_INODE_V2_IO_ROOT_MISSING;
    if (used > table->capacity) return NUS_FS_INODE_V2_IO_TABLE_FULL;

    for (i = 0u; i < table->capacity; ++i) {
        table->slots[i].inode = (nus_fs_inode_v2){0};
        table->slots[i].occupied = 0;
    }
    used = 0u;
    for (i = 0u; i < (uint64_t)count; ++i) {
        nus_fs_inode_v2 current;
        if (nus_fs_inode_v2_decode(
                scratch + (size_t)i * NUS_FS_INODE_V2_RECORD_BYTES,
                NUS_FS_INODE_V2_RECORD_BYTES, &current) != NUS_FS_INODE_V2_OK)
            return NUS_FS_INODE_V2_IO_CORRUPT;
        if (current.metadata.inode_number == 0u) continue;
        table->slots[used].inode = current;
        table->slots[used].occupied = 1;
        ++used;
    }
    table->count = used;
    return NUS_FS_INODE_V2_IO_OK;
}
