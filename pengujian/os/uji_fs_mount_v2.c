#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-fs-mount-v2.h"

#define BS 512u
#define NB 128u
typedef struct { uint8_t bytes[BS*NB]; int fail; } disk_t;
static int rd(void *ctx,uint64_t lba,uint64_t n,void *out) {
    disk_t *d=(disk_t*)ctx;
    if(d->fail || lba>NB || n>NB-lba) return -1;
    memcpy(out,d->bytes+(size_t)lba*BS,(size_t)n*BS); return 0;
}
static int wr(void *ctx,uint64_t lba,uint64_t n,const void *in) {
    disk_t *d=(disk_t*)ctx;
    if(lba>NB || n>NB-lba) return -1;
    memcpy(d->bytes+(size_t)lba*BS,in,(size_t)n*BS); return 0;
}
int main(void) {
    disk_t disk;
    nus_block_device dev;
    nus_fs_layout layout={0u,1u,1u};
    nus_fs_superblock sb={1u,BS,NB,4u,4u,16u,1u,0u};
    nus_fs_block_bitmap allocator;
    uint8_t bitmap[NB/8u]={0u}, scratch[BS], inode_scratch[BS*4u];
    nus_fs_mount mount;
    nus_fs_inode_v2_slot slots[25];
    nus_fs_inode_v2_table table={slots,25u,0u};
    nus_fs_inode_v2 root={{1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file={{2u,12u,1u,1u,1u,1u,0644u,1u,0u,NUS_FS_NODE_REGULAR},20u,1u};
    memset(&disk,0,sizeof disk);
    dev.context=&disk; dev.total_blocks=NB; dev.block_size=BS;
    dev.read_blocks=rd; dev.write_blocks=wr;
    assert(nus_fs_superblock_write(&dev,0u,&sb,scratch,sizeof scratch)==NUS_FS_SB_IO_OK);
    assert(nus_fs_block_bitmap_init((nus_fs_block_bitmap*)&(nus_fs_block_bitmap){0},bitmap,sizeof bitmap,NB,sb.data_start)==NUS_FS_BITMAP_OK);
    /* Persist reserved metadata bits in the bitmap's single block. */
    memcpy(disk.bytes+BS,bitmap,sizeof bitmap);
    assert(nus_fs_inode_v2_encode(&root,disk.bytes+4u*BS,80u)==NUS_FS_INODE_V2_OK);
    assert(nus_fs_inode_v2_encode(&file,disk.bytes+4u*BS+80u,80u)==NUS_FS_INODE_V2_OK);
    memset(&mount,0,sizeof mount);
    assert(nus_fs_mount_metadata_v2(&dev,&layout,bitmap,sizeof bitmap,
        scratch,sizeof scratch,inode_scratch,sizeof inode_scratch,
        &mount,&table)==NUS_FS_MOUNT_V2_OK);
    assert(mount.mounted==1 && table.count==2u);
    assert(table.slots[1].inode.extent_map_lba==20u);

    /* Corrupt the inode region: both published descriptors remain unchanged. */
    {
        nus_fs_mount old_mount=mount;
        nus_fs_inode_v2_table old_table=table;
        disk.bytes[4u*BS+72u]=0u;
        assert(nus_fs_mount_metadata_v2(&dev,&layout,bitmap,sizeof bitmap,
            scratch,sizeof scratch,inode_scratch,sizeof inode_scratch,
            &mount,&table)==NUS_FS_MOUNT_V2_INODE_TABLE);
        assert(memcmp(&mount,&old_mount,sizeof mount)==0);
        assert(table.count==old_table.count);
        disk.bytes[4u*BS+72u]=2u;
    }
    return 0;
}
