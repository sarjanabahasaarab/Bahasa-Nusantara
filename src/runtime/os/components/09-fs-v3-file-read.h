#ifndef NUSANTARA_COMPONENT_09_FS_V3_FILE_READ_H
#define NUSANTARA_COMPONENT_09_FS_V3_FILE_READ_H
#include "09-file-data-io.h"
#include "09-fs-mount-v3.h"

typedef enum {
    NUS_FS_V3_FILE_READ_OK = 0,
    NUS_FS_V3_FILE_READ_INVALID = 1,
    NUS_FS_V3_FILE_READ_NOT_MOUNTED = 2,
    NUS_FS_V3_FILE_READ_NOT_FOUND = 3,
    NUS_FS_V3_FILE_READ_NOT_REGULAR = 4,
    NUS_FS_V3_FILE_READ_EXTENT_MAP = 5,
    NUS_FS_V3_FILE_READ_RANGE = 6,
    NUS_FS_V3_FILE_READ_BUFFER_SMALL = 7,
    NUS_FS_V3_FILE_READ_DEVICE = 8
} nus_fs_v3_file_read_result;

/*
 * Reads one complete regular file from a successfully mounted v3 filesystem.
 * Extent-map metadata and data blocks are rechecked against the mounted
 * partition geometry and allocation bitmap before any data is returned.
 * bytes_read is published only on success. A device error may leave a
 * partially filled output buffer; callers must discard it on failure.
 */
nus_fs_v3_file_read_result nus_fs_v3_file_read(
    const nus_block_device *device, const nus_fs_v3_mount *mount,
    const nus_fs_inode_v2_table *inode_table, uint64_t inode_number,
    void *output, size_t output_capacity,
    uint8_t *extent_map_scratch, size_t extent_map_scratch_capacity,
    nus_fs_data_extent *extent_scratch, size_t extent_capacity,
    uint8_t *data_scratch, size_t data_scratch_capacity,
    size_t *bytes_read);

#endif
