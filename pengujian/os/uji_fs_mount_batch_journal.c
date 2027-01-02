#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-fs-mount-v2.h"

#define BS 512u
#define NB 128u
typedef struct { uint8_t bytes[BS*NB]; int fail_lba; unsigned flushes; } disk_t;
static int rd(void *ctx,uint64_t lba,uint64_t n,void *out) {
    disk_t *d=(disk_t*)ctx;
    if(lba>NB || n>NB-lba) return -1;
    memcpy(out,d->bytes+(size_t)lba*BS,(size_t)n*BS); return 0;
}
static int wr(void *ctx,uint64_t lba,uint64_t n,const void *in) {
    disk_t *d=(disk_t*)ctx;
    if((int)lba==d->fail_lba || lba>NB || n>NB-lba) return -1;
    memcpy(d->bytes+(size_t)lba*BS,in,(size_t)n*BS); return 0;
}
static int flush_disk(void *ctx) { ((disk_t*)ctx)->flushes++; return 0; }
int main(void) {
    disk_t disk;
    nus_block_device dev;
    nus_fs_journal_durable_device durable;
    nus_fs_layout layout={0u,1u,1u};
    nus_fs_superblock sb={1u,BS,NB,4u,4u,16u,1u,0u};
    uint8_t bitmap[NB/8u]={0u}, scratch[BS], inode_scratch[BS*4u];
    uint8_t payload[BS*5u], journal_payload[BS*7u], header[BS];
    uint64_t replayed=0u;
    nus_fs_mount mount;
    nus_fs_inode_v2_slot slots[25];
    nus_fs_inode_v2_table table={slots,25u,0u};
    nus_fs_journal_target targets[2]={{4u,4u,0u},{8u,1u,4u}};
    nus_fs_journal_range allowed[2]={{4u,4u},{8u,1u}};
    nus_fs_inode_v2 root={{1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file={{2u,12u,1u,1u,1u,1u,0644u,1u,0u,NUS_FS_NODE_REGULAR},20u,1u};
    memset(&disk,0,sizeof disk); disk.fail_lba=-1;
    dev.context=&disk; dev.total_blocks=NB; dev.block_size=BS;
    dev.read_blocks=rd; dev.write_blocks=wr;
    durable.device=&dev; durable.flush_context=&disk; durable.flush=flush_disk;
    assert(nus_fs_superblock_write(&dev,0u,&sb,scratch,sizeof scratch)==NUS_FS_SB_IO_OK);
    {
        nus_fs_block_bitmap bm;
        assert(nus_fs_block_bitmap_init(&bm,bitmap,sizeof bitmap,NB,sb.data_start)==NUS_FS_BITMAP_OK);\n        memcpy(disk.bytes+BS,bitmap,sizeof bitmap);
        memcpy(disk.bytes+BS,bitmap,sizeof bitmap);
    }
    assert(nus_fs_inode_v2_encode(&root,disk.bytes+4u*BS,80u)==NUS_FS_INODE_V2_OK);
    assert(nus_fs_inode_v2_encode(&file,disk.bytes+4u*BS+80u,80u)==NUS_FS_INODE_V2_OK);
    memcpy(payload,disk.bytes+4u*BS,BS*4u);
    memset(payload+BS*4u,0xA5,BS);
    /* Crash after COMMITTED is durable but before the first home target write. */
    disk.fail_lba=4;
    assert(nus_fs_journal_batch_commit_durable(&durable,100u,8u,targets,2u,
        payload,sizeof payload,21u,header,sizeof header)==NUS_FS_JOURNAL_DEVICE);
    disk.fail_lba=-1;
    memset(disk.bytes+4u*BS,0,BS*4u);
    memset(disk.bytes+8u*BS,0,BS);
    assert(nus_fs_mount_metadata_v2_with_durable_journal(
        &durable,&layout,100u,8u,allowed,2u,journal_payload,
        sizeof journal_payload,header,sizeof header,&replayed,
        bitmap,sizeof bitmap,scratch,sizeof scratch,inode_scratch,
        sizeof inode_scratch,&mount,&table)==NUS_FS_MOUNT_V2_OK);
    assert(replayed==21u);
    assert(mount.mounted==1 && table.count==2u);
    assert(table.slots[1].inode.metadata.inode_number==2u);
    assert(memcmp(disk.bytes+8u*BS,payload+4u*BS,BS)==0);
    return 0;
}
