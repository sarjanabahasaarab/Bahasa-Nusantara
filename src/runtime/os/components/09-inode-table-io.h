#ifndef NUSANTARA_COMPONENT_09_INODE_TABLE_IO_H
#define NUSANTARA_COMPONENT_09_INODE_TABLE_IO_H

#include <stddef.h>
#include <stdint.h>
#include "09-block-device-io.h"
#include "09-file-metadata.h"
#include "09-fs-superblock.h"
#include "09-inode-table.h"

#define NUS_FS_INODE_DISK_RECORD_BYTES 64u

typedef enum {
    NUS_FS_INODE_IO_OK = 0,
    NUS_FS_INODE_IO_INVALID = 1,
    NUS_FS_INODE_IO_RANGE = 2,
    NUS_FS_INODE_IO_BUFFER_SMALL = 3,
    NUS_FS_INODE_IO_DEVICE = 4,
    NUS_FS_INODE_IO_CORRUPT = 5,
    NUS_FS_INODE_IO_TABLE_FULL = 6,
    NUS_FS_INODE_IO_ROOT_MISSING = 7
} nus_fs_inode_io_result;

/* Fixed 64-byte little-endian inode record. An all-zero record is unused. */
nus_fs_inode_io_result nus_fs_inode_record_encode(
    const nus_fs_metadata *metadata, uint8_t *bytes, size_t length);
nus_fs_inode_io_result nus_fs_inode_record_decode(
    const uint8_t *bytes, size_t length, nus_fs_metadata *metadata,
    int *is_unused);

/*
 * Loads the inode table into caller-owned slots. Performs a validation pass
 * before changing the table, then a population pass. The scratch buffer must
 * hold one filesystem block. A second-pass device failure resets the table
 * to empty; it never leaves a partially usable table.
 */
nus_fs_inode_io_result nus_fs_inode_table_load(
    const nus_block_device *device,
    const nus_fs_superblock *superblock,
    nus_fs_inode_table *table,
    uint8_t *scratch, size_t scratch_capacity);

#endif
