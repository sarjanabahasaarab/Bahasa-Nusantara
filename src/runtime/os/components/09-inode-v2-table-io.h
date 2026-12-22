#ifndef NUSANTARA_COMPONENT_09_INODE_V2_TABLE_IO_H
#define NUSANTARA_COMPONENT_09_INODE_V2_TABLE_IO_H

#include <stddef.h>
#include <stdint.h>
#include "09-block-device-io.h"
#include "09-inode-v2.h"

typedef struct {
    nus_fs_inode_v2 inode;
    int occupied;
} nus_fs_inode_v2_slot;

typedef struct {
    nus_fs_inode_v2_slot *slots;
    size_t capacity;
    size_t count;
} nus_fs_inode_v2_table;

typedef enum {
    NUS_FS_INODE_V2_IO_OK = 0,
    NUS_FS_INODE_V2_IO_INVALID = 1,
    NUS_FS_INODE_V2_IO_RANGE = 2,
    NUS_FS_INODE_V2_IO_BUFFER_SMALL = 3,
    NUS_FS_INODE_V2_IO_DEVICE = 4,
    NUS_FS_INODE_V2_IO_CORRUPT = 5,
    NUS_FS_INODE_V2_IO_TABLE_FULL = 6,
    NUS_FS_INODE_V2_IO_DUPLICATE = 7,
    NUS_FS_INODE_V2_IO_ROOT_MISSING = 8
} nus_fs_inode_v2_io_result;

/*
 * Loads a packed array of 80-byte v2 records from a caller-supplied LBA range.
 * scratch must hold the complete table byte range. The live table is changed
 * only after every record, duplicate, and root-directory constraint is valid.
 */
nus_fs_inode_v2_io_result nus_fs_inode_v2_table_load(
    const nus_block_device *device, uint64_t table_lba, uint64_t table_blocks,
    uint64_t root_inode, nus_fs_inode_v2_table *table,
    uint8_t *scratch, size_t scratch_capacity);

#endif
