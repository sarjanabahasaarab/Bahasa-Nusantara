#ifndef NUSANTARA_COMPONENT_09_FS_MOUNT_H
#define NUSANTARA_COMPONENT_09_FS_MOUNT_H

#include <stddef.h>
#include <stdint.h>
#include "09-block-bitmap.h"
#include "09-fs-layout.h"
#include "09-superblock-io.h"

typedef struct {
    int mounted;
    nus_fs_superblock superblock;
    nus_fs_layout layout;
    nus_fs_block_bitmap allocator;
} nus_fs_mount;

typedef enum {
    NUS_FS_MOUNT_OK = 0,
    NUS_FS_MOUNT_INVALID = 1,
    NUS_FS_MOUNT_SUPERBLOCK = 2,
    NUS_FS_MOUNT_LAYOUT = 3,
    NUS_FS_MOUNT_BITMAP_IO = 4,
    NUS_FS_MOUNT_BITMAP_CORRUPT = 5
} nus_fs_mount_result;

/*
 * Loads and validates filesystem metadata using caller-owned buffers.
 * bitmap_buffer must hold ceil(total_blocks/8) bytes; scratch_buffer must
 * hold at least one device block. The bitmap buffer becomes the allocator's
 * live in-memory bitmap on success.
 *
 * All blocks below data_start must be marked allocated in the on-disk
 * bitmap. Padding bits beyond total_blocks must also be set. The mount
 * descriptor is unchanged on failure; bitmap_buffer is scratch storage and
 * may contain bytes read from the device after a failed validation.
 *
 * The superblock v1 format does not store bitmap location. Therefore layout
 * (including bitmap_lba and bitmap_blocks) is supplied by the caller.
 */
nus_fs_mount_result nus_fs_mount_metadata(
    const nus_block_device *device,
    const nus_fs_layout *layout,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *scratch_buffer, size_t scratch_capacity,
    nus_fs_mount *mount_output);

#endif
