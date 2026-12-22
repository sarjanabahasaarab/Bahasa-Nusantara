#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-inode-v2-table-io.h"

#define BS 512u
#define NB 16u
typedef struct { uint8_t bytes[BS * NB]; int fail; } disk_t;
static int read_disk(void *ctx, uint64_t lba, uint64_t n, void *out) {
    disk_t *d = (disk_t *)ctx;
    if (d->fail || lba > NB || n > NB-lba) return -1;
    memcpy(out, d->bytes + (size_t)lba*BS, (size_t)n*BS);
    return 0;
}
static int write_disk(void *ctx, uint64_t lba, uint64_t n, const void *in) {
    disk_t *d = (disk_t *)ctx;
    if (lba > NB || n > NB-lba) return -1;
    memcpy(d->bytes + (size_t)lba*BS, in, (size_t)n*BS);
    return 0;
}
int main(void) {
    disk_t disk;
    nus_block_device dev;
    nus_fs_inode_v2_slot slots[4];
    nus_fs_inode_v2_table table = {slots,4u,0u};
    uint8_t scratch[BS];
    nus_fs_inode_v2 root = {{1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file = {{2u,20u,1u,1u,1u,1u,0644u,1u,0u,NUS_FS_NODE_REGULAR},5u,1u};
    memset(&disk,0,sizeof disk);
    dev.context=&disk; dev.total_blocks=NB; dev.block_size=BS;
    dev.read_blocks=read_disk; dev.write_blocks=write_disk;
    assert(nus_fs_inode_v2_encode(&root,disk.bytes+2u*BS,80u)==NUS_FS_INODE_V2_OK);
    assert(nus_fs_inode_v2_encode(&file,disk.bytes+2u*BS+80u,80u)==NUS_FS_INODE_V2_OK);
    assert(nus_fs_inode_v2_table_load(&dev,2u,1u,1u,&table,scratch,sizeof scratch)==NUS_FS_INODE_V2_IO_OK);
    assert(table.count==2u && table.slots[1].inode.extent_map_lba==5u);
    assert(nus_fs_inode_v2_table_load(&dev,2u,1u,1u,&table,scratch,100u)==NUS_FS_INODE_V2_IO_BUFFER_SMALL);
    assert(table.count==2u);
    /* Duplicate inode identifiers are rejected without changing the live table. */
    assert(nus_fs_inode_v2_encode(&root,disk.bytes+2u*BS+80u,80u)==NUS_FS_INODE_V2_OK);
    assert(nus_fs_inode_v2_table_load(&dev,2u,1u,1u,&table,scratch,sizeof scratch)==NUS_FS_INODE_V2_IO_DUPLICATE);
    assert(table.count==2u);
    disk.fail=1;
    assert(nus_fs_inode_v2_table_load(&dev,2u,1u,1u,&table,scratch,sizeof scratch)==NUS_FS_INODE_V2_IO_DEVICE);
    assert(table.count==2u);
    assert(nus_fs_inode_v2_table_load(&dev,NB,1u,1u,&table,scratch,sizeof scratch)==NUS_FS_INODE_V2_IO_RANGE);
    return 0;
}
