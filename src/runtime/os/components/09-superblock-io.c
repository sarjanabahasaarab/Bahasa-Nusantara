#include "09-superblock-io.h"

static int device_and_buffer_valid(const nus_block_device *device,
                                   uint64_t lba, uint8_t *scratch,
                                   size_t capacity) {
    if(device==0 || scratch==0 || device->block_size<NUS_FS_SUPERBLOCK_BYTES ||
       device->block_size==0u || device->total_blocks==0u ||
       lba>=device->total_blocks) return 0;
    return capacity >= (size_t)device->block_size;
}

nus_fs_superblock_io_result nus_fs_superblock_read(
    const nus_block_device *device, uint64_t lba,
    uint8_t *scratch, size_t scratch_capacity,
    nus_fs_superblock *output) {
    nus_fs_superblock decoded;
    if(output==0 || device==0 || scratch==0) return NUS_FS_SB_IO_INVALID;
    if(device->block_size<NUS_FS_SUPERBLOCK_BYTES || device->block_size==0u ||
       device->total_blocks==0u) return NUS_FS_SB_IO_INVALID;
    if(scratch_capacity<(size_t)device->block_size)
        return NUS_FS_SB_IO_BUFFER_SMALL;
    if(lba>=device->total_blocks) return NUS_FS_SB_IO_INVALID;
    if(nus_block_device_read(device,lba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_SB_IO_DEVICE;
    if(nus_fs_superblock_decode(scratch,scratch_capacity,&decoded)!=NUS_FS_SB_OK)
        return NUS_FS_SB_IO_FORMAT;
    if(decoded.block_size!=device->block_size ||
       decoded.total_blocks>device->total_blocks ||
       lba>=decoded.total_blocks) return NUS_FS_SB_IO_FORMAT;
    *output=decoded;
    return NUS_FS_SB_IO_OK;
}

nus_fs_superblock_io_result nus_fs_superblock_write(
    const nus_block_device *device, uint64_t lba,
    const nus_fs_superblock *superblock,
    uint8_t *scratch, size_t scratch_capacity) {
    if(superblock==0 || device==0 || scratch==0) return NUS_FS_SB_IO_INVALID;
    if(!device_and_buffer_valid(device,lba,scratch,scratch_capacity))
        return scratch_capacity < (device!=0 ? (size_t)device->block_size : 0u)
            ? NUS_FS_SB_IO_BUFFER_SMALL : NUS_FS_SB_IO_INVALID;
    if(superblock->block_size!=device->block_size ||
       superblock->total_blocks>device->total_blocks ||
       lba>=superblock->total_blocks) return NUS_FS_SB_IO_FORMAT;
    {
        nus_fs_superblock_result encoded =
            nus_fs_superblock_encode(superblock,scratch,scratch_capacity);
        if(encoded!=NUS_FS_SB_OK) return NUS_FS_SB_IO_FORMAT;
    }
    {
        size_t i;
        for(i=NUS_FS_SUPERBLOCK_BYTES;i<(size_t)device->block_size;++i)
            scratch[i]=0u;
    }
    return nus_block_device_write(device,lba,1u,scratch,scratch_capacity)==NUS_BLOCK_IO_OK
        ? NUS_FS_SB_IO_OK : NUS_FS_SB_IO_DEVICE;
}
