#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-bitmap-persistence.h"

typedef struct { uint8_t data[64u * 32u]; int fail; } bitmap_disk;
static int disk_read(void *ctx,uint64_t lba,uint64_t count,void *buffer) {
    bitmap_disk *d=(bitmap_disk *)ctx;
    if(d->fail) return -1;
    memcpy(buffer,d->data+(size_t)lba*32u,(size_t)count*32u);
    return 0;
}
static int disk_write(void *ctx,uint64_t lba,uint64_t count,const void *buffer) {
    bitmap_disk *d=(bitmap_disk *)ctx;
    if(d->fail) return -1;
    memcpy(d->data+(size_t)lba*32u,buffer,(size_t)count*32u);
    return 0;
}

int main(void) {
    bitmap_disk disk={{0},0};
    nus_block_device dev={&disk,64u,32u,disk_read,disk_write};
    uint8_t original[4]={0xA5u,0x5Au,0xC3u,0x3Cu};
    uint8_t loaded[4]={0u,0u,0u,0u};
    uint8_t scratch[32];
    /* 32 blocks need exactly four bitmap bytes and one disk block. */
    assert(nus_fs_block_bitmap_store(&dev,4u,32u,original,sizeof original,
                                    scratch,sizeof scratch)==NUS_FS_BITMAP_IO_OK);
    assert(memcmp(disk.data+4u*32u,original,sizeof original)==0);
    for(size_t i=sizeof original;i<sizeof scratch;++i) assert(scratch[i]==0u);
    assert(nus_fs_block_bitmap_load(&dev,4u,32u,loaded,sizeof loaded,
                                    scratch,sizeof scratch)==NUS_FS_BITMAP_IO_OK);
    assert(memcmp(original,loaded,sizeof original)==0);

    assert(nus_fs_block_bitmap_store(&dev,64u,32u,original,sizeof original,
                                    scratch,sizeof scratch)==NUS_FS_BITMAP_IO_DEVICE);
    assert(nus_fs_block_bitmap_store(&dev,4u,33u,original,4u,
                                    scratch,sizeof scratch)==NUS_FS_BITMAP_IO_CAPACITY);
    assert(nus_fs_block_bitmap_store(&dev,4u,32u,original,3u,
                                    scratch,sizeof scratch)==NUS_FS_BITMAP_IO_CAPACITY);
    assert(nus_fs_block_bitmap_store(&dev,4u,32u,original,sizeof original,
                                    scratch,31u)==NUS_FS_BITMAP_IO_CAPACITY);
    disk.fail=1;
    memset(loaded,0xEE,sizeof loaded);
    assert(nus_fs_block_bitmap_load(&dev,4u,32u,loaded,sizeof loaded,
                                    scratch,sizeof scratch)==NUS_FS_BITMAP_IO_DEVICE);
    for(size_t i=0;i<sizeof loaded;++i) assert(loaded[i]==0xEEu);
    return 0;
}
