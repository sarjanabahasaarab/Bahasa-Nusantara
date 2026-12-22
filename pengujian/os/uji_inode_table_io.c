#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-inode-table-io.h"

#define BS 512u
#define NB 64u
typedef struct { uint8_t data[BS*NB]; int fail; } disk_t;
static int rd(void *ctx,uint64_t lba,uint64_t n,void *buf) {
    disk_t *d=(disk_t*)ctx;
    if(d->fail || lba>NB || n>NB-lba) return -1;
    memcpy(buf,d->data+(size_t)lba*BS,(size_t)n*BS); return 0;
}
static int wr(void *ctx,uint64_t lba,uint64_t n,const void *buf) {
    disk_t *d=(disk_t*)ctx;
    if(lba>NB || n>NB-lba) return -1;
    memcpy(d->data+(size_t)lba*BS,buf,(size_t)n*BS); return 0;
}
int main(void) {
    disk_t disk;
    nus_block_device dev;
    nus_fs_superblock sb={1u,BS,NB,4u,1u,8u,1u,0u};
    nus_fs_inode_slot slots[4];
    nus_fs_inode_table table;
    uint8_t scratch[BS];
    nus_fs_metadata root={1u,0u,10u,10u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY};
    nus_fs_metadata file={2u,123u,11u,12u,100u,100u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
    uint8_t record[64];
    nus_fs_metadata decoded;
    int unused=0;

    memset(&disk,0,sizeof disk);
    dev.context=&disk; dev.total_blocks=NB; dev.block_size=BS;
    dev.read_blocks=rd; dev.write_blocks=wr;
    assert(nus_fs_inode_record_encode(&root,record,sizeof record)==NUS_FS_INODE_IO_OK);
    assert(nus_fs_inode_record_decode(record,sizeof record,&decoded,&unused)==NUS_FS_INODE_IO_OK);
    assert(!unused && decoded.inode_number==1u && decoded.type==NUS_FS_NODE_DIRECTORY);
    assert(nus_fs_inode_record_encode(&file,disk.data+4u*BS,64u)==NUS_FS_INODE_IO_OK);
    assert(nus_fs_inode_record_encode(&root,disk.data+4u*BS+64u,64u)==NUS_FS_INODE_IO_OK);
    assert(nus_fs_inode_table_init(&table,slots,4u)==NUS_FS_INODE_OK);
    assert(nus_fs_inode_table_load(&dev,&sb,&table,scratch,sizeof scratch)==NUS_FS_INODE_IO_OK);
    assert(table.count==2u);
    assert(nus_fs_inode_table_find(&table,1u)!=0);
    assert(nus_fs_inode_table_find(&table,2u)->size_bytes==123u);

    /* Invalid reserved bytes are rejected before table contents are changed. */
    disk.data[4u*BS+56u]=1u;
    assert(nus_fs_inode_table_load(&dev,&sb,&table,scratch,sizeof scratch)==NUS_FS_INODE_IO_CORRUPT);
    assert(table.count==2u);
    disk.data[4u*BS+56u]=0u;

    /* Root inode must exist and be a directory. */
    memset(disk.data+4u*BS,0,BS);
    assert(nus_fs_inode_record_encode(&file,disk.data+4u*BS,64u)==NUS_FS_INODE_IO_OK);
    assert(nus_fs_inode_table_load(&dev,&sb,&table,scratch,sizeof scratch)==NUS_FS_INODE_IO_ROOT_MISSING);

    /* Failed read during first pass does not mutate the current table. */
    disk.fail=1;
    assert(nus_fs_inode_table_load(&dev,&sb,&table,scratch,sizeof scratch)==NUS_FS_INODE_IO_DEVICE);
    assert(table.count==2u);
    return 0;
}
