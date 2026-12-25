#ifndef NUSANTARA_COMPONENT_09_FS_MOUNT_V2_FORMAT_H
#define NUSANTARA_COMPONENT_09_FS_MOUNT_V2_FORMAT_H
#include <stddef.h>
#include <stdint.h>
#include "09-block-bitmap.h"
#include "09-block-device-io.h"
#include "09-fs-superblock-v2.h"
#include "09-inode-v2-table-io.h"

typedef struct {
    int mounted;
    nus_fs_superblock_v2 superblock;
    nus_fs_block_bitmap allocator;
} nus_fs_v2_mount;

typedef enum {
    NUS_FS_V2_MOUNT_OK = 0,
    NUS_FS_V2_MOUNT_INVALID = 1,
    NUS_FS_V2_MOUNT_SUPERBLOCK_IO = 2,
    NUS_FS_V2_MOUNT_FORMAT = 3,
    NUS_FS_V2_MOUNT_DEVICE_MISMATCH = 4,
    NUS_FS_V2_MOUNT_BITMAP_IO = 5,
    NUS_FS_V2_MOUNT_BITMAP_CORRUPT = 6,
    NUS_FS_V2_MOUNT_INODE_TABLE = 7
} nus_fs_v2_mount_result;

/* Reads the v2 superblock from LBA 0. Caller owns bitmap/scratch/table buffers.
 * Outputs are published only after superblock, bitmap and inode table validate. */
nus_fs_v2_mount_result nus_fs_mount_v2(
    const nus_block_device *device,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *scratch, size_t scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_v2_mount *mount_output,
    nus_fs_inode_v2_table *inode_table);
#endif
