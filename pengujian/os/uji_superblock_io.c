#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-superblock-io.h"

typedef struct { uint8_t bytes[16u*512u]; int fail; } disk_t;
static int rd(void *ctx,uint64_t lba,uint64_t count,void *buf) {
    disk_t *d=(disk_t *)ctx;
    if(d->fail || lba+count>16u) return -1;
    memcpy(buf,d->bytes+(size_t)lba*512u,(size_t)count*512u); return 0;
}
static int wr(void *ctx,uint64_t lba,uint64_t count,const void *buf) {
    disk_t *d=(disk_t *)ctx;
    if(d->fail || lba+count>16u) return -1;
    memcpy(d->bytes+(size_t)lba*512u,buf,(size_t)count*512u); return 0;
}
int main(void) {
    disk_t disk={{0},0};
    nus_block_device dev={&disk,16u,512u,rd,wr};
    nus_fs_superblock sb={1u,512u,16u,2u,2u,4u,1u,0u}, got={0};
    uint8_t scratch[512];
    assert(nus_fs_superblock_write(&dev,0u,&sb,scratch,sizeof scratch)==NUS_FS_SB_IO_OK);
    for(size_t i=64u;i<sizeof scratch;++i) assert(disk.bytes[i]==0u);
    assert(nus_fs_superblock_read(&dev,0u,scratch,sizeof scratch,&got)==NUS_FS_SB_IO_OK);
    assert(got.total_blocks==16u && got.inode_table_start==2u &&
           got.inode_table_blocks==2u && got.data_start==4u && got.root_inode==1u);
    assert(nus_fs_superblock_read(&dev,16u,scratch,sizeof scratch,&got)==NUS_FS_SB_IO_INVALID);
    assert(nus_fs_superblock_read(&dev,0u,scratch,63u,&got)==NUS_FS_SB_IO_BUFFER_SMALL);
    {
        nus_fs_superblock short_volume=sb;
        short_volume.total_blocks=8u;
        assert(nus_fs_superblock_write(&dev,8u,&short_volume,scratch,sizeof scratch)==NUS_FS_SB_IO_INVALID);
        assert(nus_fs_superblock_write(&dev,9u,&short_volume,scratch,sizeof scratch)==NUS_FS_SB_IO_INVALID);
    }
    disk.bytes[0]='X';
    assert(nus_fs_superblock_read(&dev,0u,scratch,sizeof scratch,&got)==NUS_FS_SB_IO_FORMAT);
    disk.fail=1;
    assert(nus_fs_superblock_read(&dev,0u,scratch,sizeof scratch,&got)==NUS_FS_SB_IO_DEVICE);
    return 0;
}
