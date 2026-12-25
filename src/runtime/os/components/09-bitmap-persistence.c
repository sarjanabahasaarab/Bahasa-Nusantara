#include "09-bitmap-persistence.h"
#include <string.h>

static int transfer_size(const nus_block_device *device, uint64_t total_blocks,
                         size_t bitmap_capacity, size_t scratch_capacity,
                         size_t *bitmap_bytes, size_t *transfer_bytes,
                         uint64_t *transfer_blocks) {
    uint64_t bytes64, blocks64, transfer64;
    if (device == 0 || total_blocks == 0u || device->block_size == 0u)
        return 0;
    bytes64 = total_blocks / 8u + ((total_blocks % 8u) != 0u);
    if (bytes64 > (uint64_t)SIZE_MAX || bitmap_capacity < (size_t)bytes64)
        return 0;
    blocks64 = bytes64 / device->block_size +
               ((bytes64 % device->block_size) != 0u);
    if (blocks64 == 0u || blocks64 > UINT64_MAX / device->block_size)
        return 0;
    transfer64 = blocks64 * device->block_size;
    if (transfer64 > (uint64_t)SIZE_MAX ||
        scratch_capacity < (size_t)transfer64) return 0;
    *bitmap_bytes = (size_t)bytes64;
    *transfer_bytes = (size_t)transfer64;
    *transfer_blocks = blocks64;
    return 1;
}

nus_fs_bitmap_io_result nus_fs_block_bitmap_store(
    const nus_block_device *device, uint64_t bitmap_lba,
    uint64_t total_blocks, const uint8_t *bitmap, size_t bitmap_capacity,
    uint8_t *scratch, size_t scratch_capacity) {
    size_t bitmap_bytes, transfer_bytes;
    uint64_t transfer_blocks;
    if (bitmap == 0 || scratch == 0 ||
        !transfer_size(device,total_blocks,bitmap_capacity,scratch_capacity,
                       &bitmap_bytes,&transfer_bytes,&transfer_blocks))
        return NUS_FS_BITMAP_IO_CAPACITY;
    memset(scratch,0,transfer_bytes);
    memcpy(scratch,bitmap,bitmap_bytes);
    if (nus_block_device_write(device,bitmap_lba,transfer_blocks,
                               scratch,transfer_bytes) != NUS_BLOCK_IO_OK)
        return NUS_FS_BITMAP_IO_DEVICE;
    return NUS_FS_BITMAP_IO_OK;
}

nus_fs_bitmap_io_result nus_fs_block_bitmap_load(
    const nus_block_device *device, uint64_t bitmap_lba,
    uint64_t total_blocks, uint8_t *bitmap, size_t bitmap_capacity,
    uint8_t *scratch, size_t scratch_capacity) {
    size_t bitmap_bytes, transfer_bytes;
    uint64_t transfer_blocks;
    if (bitmap == 0 || scratch == 0 ||
        !transfer_size(device,total_blocks,bitmap_capacity,scratch_capacity,
                       &bitmap_bytes,&transfer_bytes,&transfer_blocks))
        return NUS_FS_BITMAP_IO_CAPACITY;
    if (nus_block_device_read(device,bitmap_lba,transfer_blocks,
                              scratch,transfer_bytes) != NUS_BLOCK_IO_OK)
        return NUS_FS_BITMAP_IO_DEVICE;
    memcpy(bitmap,scratch,bitmap_bytes);
    return NUS_FS_BITMAP_IO_OK;
}
