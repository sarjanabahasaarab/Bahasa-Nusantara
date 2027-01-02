#ifndef NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_IO_H
#define NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_IO_H

#include "09-directory-record.h"
#include "09-block-device-io.h"
#include "09-inode-v2-table-io.h"

typedef enum {
    NUS_FS_DIR_IO_OK = 0,
    NUS_FS_DIR_IO_INVALID = 1,
    NUS_FS_DIR_IO_RANGE = 2,
    NUS_FS_DIR_IO_BUFFER_SMALL = 3,
    NUS_FS_DIR_IO_DEVICE = 4,
    NUS_FS_DIR_IO_CORRUPT = 5,
    NUS_FS_DIR_IO_TABLE = 6
} nus_fs_directory_io_result;

/* Caller exclusively reserves the LBA range. Store writes all reserved blocks
 * and zero-fills unused directory slots and trailing block padding. */
nus_fs_directory_io_result nus_fs_directory_records_store(
    const nus_block_device *device, uint64_t metadata_lba,
    const nus_fs_directory_table *directories,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_written);

/* Loads a complete reserved directory-record region and validates references
 * against the already-loaded inode table. */
nus_fs_directory_io_result nus_fs_directory_records_load(
    const nus_block_device *device, uint64_t metadata_lba,
    uint64_t metadata_blocks, const nus_fs_inode_table *inodes,
    nus_fs_directory_table *directories,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_read);

/* Version-2 inode adapter. adapter_slots is caller-owned scratch storage with
 * at least inodes->capacity elements; it is not retained after this call. */
nus_fs_directory_io_result nus_fs_directory_records_load_v2(
    const nus_block_device *device, uint64_t metadata_lba,
    uint64_t metadata_blocks, const nus_fs_inode_v2_table *inodes,
    nus_fs_inode_slot *adapter_slots, size_t adapter_capacity,
    nus_fs_directory_table *directories,
    uint8_t *buffer, size_t buffer_capacity, uint64_t *blocks_read);

#endif
