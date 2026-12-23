#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-inode-v2-table-io.h"
#define BS 512u
#define NB 16u
typedef struct { uint8_t bytes[BS*NB]; int fail_read; int fail_write; } disk_t;
static int rd(void *ctx,uint64_t lba,uint64_t n,void *out) {
 disk_t *d=(disk_t*)ctx; if(d->fail_read||lba>NB||n>NB-lba)return -1;
 memcpy(out,d->bytes+(size_t)lba*BS,(size_t)n*BS); return 0;
}
static int wr(void *ctx,uint64_t lba,uint64_t n,const void *in) {
 disk_t *d=(disk_t*)ctx; if(d->fail_write||lba>NB||n>NB-lba)return -1;
 memcpy(d->bytes+(size_t)lba*BS,in,(size_t)n*BS); return 0;
}
int main(void) {
 disk_t disk; nus_block_device dev;
 nus_fs_inode_v2_slot slots[8],loaded_slots[8];
 nus_fs_inode_v2_table table={slots,8u,0u},loaded={loaded_slots,8u,0u};
 uint8_t scratch[BS]; uint64_t written=99u;
 nus_fs_inode_v2 root={{1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
 nus_fs_inode_v2 file={{2u,20u,1u,1u,1u,1u,0644u,1u,0u,NUS_FS_NODE_REGULAR},5u,1u};
 memset(&disk,0,sizeof disk); memset(slots,0,sizeof slots);
 dev.context=&disk;dev.total_blocks=NB;dev.block_size=BS;dev.read_blocks=rd;dev.write_blocks=wr;
 slots[0].inode=root;slots[0].occupied=1;
 slots[1].inode=file;slots[1].occupied=1;table.count=2u;
 assert(nus_fs_inode_v2_table_store(&dev,2u,1u,1u,&table,scratch,sizeof scratch,&written)==NUS_FS_INODE_V2_IO_OK);
 assert(written==1u);
 assert(nus_fs_inode_v2_table_load(&dev,2u,1u,1u,&loaded,scratch,sizeof scratch)==NUS_FS_INODE_V2_IO_OK);
 assert(loaded.count==2u && loaded.slots[0].inode.metadata.inode_number==1u);
 assert(loaded.slots[1].inode.extent_map_lba==5u);
 for(size_t i=160u;i<BS;++i) assert(disk.bytes[2u*BS+i]==0u);
 slots[1].inode.metadata.inode_number=1u;written=99u;
 assert(nus_fs_inode_v2_table_store(&dev,2u,1u,1u,&table,scratch,sizeof scratch,&written)==NUS_FS_INODE_V2_IO_DUPLICATE);
 assert(written==99u);
 slots[1].inode=file;table.count=1u;
 assert(nus_fs_inode_v2_table_store(&dev,2u,1u,1u,&table,scratch,sizeof scratch,&written)==NUS_FS_INODE_V2_IO_CORRUPT);
 table.count=2u;disk.fail_write=1;
 assert(nus_fs_inode_v2_table_store(&dev,2u,1u,1u,&table,scratch,sizeof scratch,&written)==NUS_FS_INODE_V2_IO_DEVICE);
 assert(written==99u);
 return 0;
}
