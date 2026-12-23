#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-fs-mount-v2-format.h"

#define BS 512u
#define NB 128u
typedef struct { uint8_t data[BS*NB]; } disk_t;
static int read_disk(void *ctx,uint64_t lba,uint64_t n,void *out) {
    disk_t *d=(disk_t*)ctx;
    if(lba>NB || n>NB-lba) return -1;
    memcpy(out,d->data+(size_t)lba*BS,(size_t)n*BS); return 0;
}
static int write_disk(void *ctx,uint64_t lba,uint64_t n,const void *in) {
    disk_t *d=(disk_t*)ctx;
    if(lba>NB || n>NB-lba) return -1;
    memcpy(d->data+(size_t)lba*BS,in,(size_t)n*BS); return 0;
}
int main(void) {
    disk_t disk;
    nus_block_device dev;
    nus_fs_superblock_v2 sb={2u,128u,BS,2u,80u,1u,24u,
        NB,1u,1u,2u,4u,6u,1u,0u};
    nus_fs_v2_mount mount;
    nus_fs_inode_v2_slot slots[25];
    nus_fs_inode_v2_table table={slots,25u,0u};
    nus_fs_inode_v2 root={{1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    uint8_t bitmap[NB/8u], scratch[BS], inode_scratch[BS*4u];
    memset(&disk,0,sizeof disk);
    dev.context=&disk; dev.total_blocks=NB; dev.block_size=BS;
    dev.read_blocks=read_disk; dev.write_blocks=write_disk;
    assert(nus_fs_superblock_v2_encode(&sb,disk.data,BS)==NUS_FS_SB_V2_OK);
    memset(bitmap,0,sizeof bitmap);
    for(unsigned i=0;i<6u;i++) bitmap[i/8u]|=(uint8_t)(1u<<(i%8u));
    /* A data block already allocated on disk must remain allocated after mount. */
    bitmap[9u/8u]|=(uint8_t)(1u<<(9u%8u));
    memcpy(disk.data+BS,bitmap,sizeof bitmap);
    assert(nus_fs_inode_v2_encode(&root,disk.data+2u*BS,80u)==NUS_FS_INODE_V2_OK);
    memset(&mount,0,sizeof mount);
    assert(nus_fs_mount_v2(&dev,bitmap,sizeof bitmap,scratch,sizeof scratch,
        inode_scratch,sizeof inode_scratch,&mount,&table)==NUS_FS_V2_MOUNT_OK);
    assert(mount.mounted==1 && mount.superblock.format_version==2u);
    assert(table.count==1u && table.slots[0].inode.metadata.inode_number==1u);
    assert(nus_fs_block_is_allocated(&mount.allocator,9u));
    assert(mount.allocator.allocated_count==7u);
    {
        nus_fs_v2_mount before=mount;
        bitmap[0]&=(uint8_t)~1u;
        memcpy(disk.data+BS,bitmap,sizeof bitmap);
        assert(nus_fs_mount_v2(&dev,bitmap,sizeof bitmap,scratch,sizeof scratch,
            inode_scratch,sizeof inode_scratch,&mount,&table)==NUS_FS_V2_MOUNT_BITMAP_CORRUPT);
        assert(memcmp(&mount,&before,sizeof mount)==0);
    }
    return 0;
}
