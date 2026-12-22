#ifndef NUSANTARA_COMPONENT_09_SUPERBLOCK_IO_H
#define NUSANTARA_COMPONENT_09_SUPERBLOCK_IO_H

#include <stddef.h>
#include <stdint.h>
#include "09-block-device-io.h"
#include "09-fs-superblock.h"

typedef enum {
    NUS_FS_SB_IO_OK = 0,
    NUS_FS_SB_IO_INVALID = 1,
    NUS_FS_SB_IO_BUFFER_SMALL = 2,
    NUS_FS_SB_IO_FORMAT = 3,
    NUS_FS_SB_IO_DEVICE = 4
} nus_fs_superblock_io_result;

/* Caller supplies one full device-block scratch buffer. */
nus_fs_superblock_io_result nus_fs_superblock_read(
    const nus_block_device *device, uint64_t lba,
    uint8_t *scratch, size_t scratch_capacity,
    nus_fs_superblock *output);
nus_fs_superblock_io_result nus_fs_superblock_write(
    const nus_block_device *device, uint64_t lba,
    const nus_fs_superblock *superblock,
    uint8_t *scratch, size_t scratch_capacity);

#endif
