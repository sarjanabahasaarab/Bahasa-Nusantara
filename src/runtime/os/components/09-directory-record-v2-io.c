#include "09-directory-record-v2-io.h"
#include <stdint.h>
static nus_fs_directory_io_result decode_result(
    nus_fs_directory_record_result result) {
    if (result == NUS_FS_DIR_RECORD_OK) return NUS_FS_DIR_IO_OK;
    if (result == NUS_FS_DIR_RECORD_INVALID) return NUS_FS_DIR_IO_INVALID;
    if (result == NUS_FS_DIR_RECORD_TABLE_FULL) return NUS_FS_DIR_IO_TABLE;
    return NUS_FS_DIR_IO_CORRUPT;
}
nus_fs_directory_io_result nus_fs_directory_records_v2_load(
    const nus_block_device *device, uint64_t metadata_lba,
    uint64_t metadata_blocks, const nus_fs_inode_v2_table *inodes,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries, size_t candidate_capacity,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_read) {
    uint64_t bytes64;
    nus_fs_directory_record_result decoded;
    if (device == 0 || device->read_blocks == 0 || device->block_size == 0u ||
        metadata_blocks == 0u || inodes == 0 || directories == 0 ||
        candidate_entries == 0 || buffer == 0 || blocks_read == 0)
        return NUS_FS_DIR_IO_INVALID;
    if (metadata_lba >= device->total_blocks ||
        metadata_blocks > device->total_blocks - metadata_lba)
        return NUS_FS_DIR_IO_RANGE;
    if (metadata_blocks > UINT64_MAX / device->block_size ||
        metadata_blocks > (uint64_t)(SIZE_MAX / device->block_size))
        return NUS_FS_DIR_IO_BUFFER_SMALL;
    bytes64 = metadata_blocks * (uint64_t)device->block_size;
    if (bytes64 > buffer_capacity || bytes64 > SIZE_MAX ||
        bytes64 % NUS_FS_DIRECTORY_RECORD_BYTES != 0u)
        return NUS_FS_DIR_IO_BUFFER_SMALL;
    /*
     * Read one filesystem block per request. Block devices may impose a
     * smaller maximum transfer than the full directory table (for example,
     * a VirtIO DMA bounce buffer). The caller-provided buffer is still
     * validated for the complete table before any I/O is issued.
     */
    for (uint64_t block = 0u; block < metadata_blocks; ++block) {
        size_t offset = (size_t)(block * (uint64_t)device->block_size);
        if (nus_block_device_read(device, metadata_lba + block, 1u,
                buffer + offset, device->block_size) != NUS_BLOCK_IO_OK)
            return NUS_FS_DIR_IO_DEVICE;
    }
    decoded = nus_fs_directory_record_v2_load(buffer, (size_t)bytes64,
        inodes, directories, candidate_entries, candidate_capacity);
    {
        nus_fs_directory_io_result result = decode_result(decoded);
        if (result != NUS_FS_DIR_IO_OK) return result;
    }
    *blocks_read = metadata_blocks;
    return NUS_FS_DIR_IO_OK;
}
