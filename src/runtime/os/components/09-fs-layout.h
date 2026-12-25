#ifndef NUSANTARA_COMPONENT_09_FS_LAYOUT_H
#define NUSANTARA_COMPONENT_09_FS_LAYOUT_H

#include <stdint.h>
#include "09-block-device-io.h"
#include "09-fs-superblock.h"

typedef struct {
    uint64_t superblock_lba;
    uint64_t bitmap_lba;
    uint64_t bitmap_blocks;
} nus_fs_layout;

typedef enum {
    NUS_FS_LAYOUT_OK = 0,
    NUS_FS_LAYOUT_INVALID = 1,
    NUS_FS_LAYOUT_DEVICE_MISMATCH = 2,
    NUS_FS_LAYOUT_BITMAP_CAPACITY = 3,
    NUS_FS_LAYOUT_OUT_OF_RANGE = 4,
    NUS_FS_LAYOUT_OVERLAP = 5
} nus_fs_layout_result;

/*
 * Validates the physical extents described by the superblock and layout.
 * The bitmap extent must fit before data_start and must not overlap the
 * superblock or inode table. The superblock format remains version 1.
 */
nus_fs_layout_result nus_fs_layout_validate(
    const nus_block_device *device,
    const nus_fs_superblock *superblock,
    const nus_fs_layout *layout);

#endif
