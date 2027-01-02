#include "../../src/runtime/os/components/09-filesystem-namespace-batch.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define BS 512u
#define NB 48u
typedef struct { uint8_t bytes[NB*BS];unsigned flushes;unsigned fail_flush; } disk;
static int rd(void*c,uint64_t l,uint64_t n,void*out){disk*d=c;if(l>NB||n>NB-l)return -1;memcpy(out,d->bytes+(size_t)l*BS,(size_t)n*BS);return 0;}
static int wr(void*c,uint64_t l,uint64_t n,const void*in){disk*d=c;if(l>NB||n>NB-l)return -1;memcpy(d->bytes+(size_t)l*BS,in,(size_t)n*BS);return 0;}
static int fl(void*c){disk*d=c;++d->flushes;return d->fail_flush&&d->flushes==d->fail_flush?-1:0;}
int main(void){
 disk d; nus_block_device dev; nus_fs_journal_durable_device durable;
 nus_fs_inode_v2_slot is[16],cis[16];nus_fs_inode_v2_table it,ci;
 nus_fs_directory_entry de[16],cde[16];nus_fs_directory_table dt,cd;
 uint8_t payload[BS*4u],scratch[BS];nus_fs_inode_v2 root={0},file={0};
 memset(&d,0,sizeof d);memset(is,0,sizeof is);memset(de,0,sizeof de);
 dev.context=&d;dev.total_blocks=NB;dev.block_size=BS;dev.read_blocks=rd;dev.write_blocks=wr;
 durable.device=&dev;durable.flush_context=&d;durable.flush=fl;
 it.slots=is;it.capacity=12u;it.count=1u;
 root.metadata.inode_number=1u;root.metadata.type=NUS_FS_NODE_DIRECTORY;root.metadata.permissions=0755u;
 is[0].inode=root;is[0].occupied=1;
 dt.entries=de;dt.capacity=16u;dt.count=0u;
 assert(nus_fs_inode_v2_table_encode(&it,2u,BS,1u,payload,BS*2u)==NUS_FS_INODE_V2_IO_OK);
 memset(payload+BS*2u,0,BS*2u);
 assert(nus_fs_namespace_create_journaled_durable(&durable,1u,2u,2u,4u,2u,
   &it,&dt,cis,16u,cde,16u,&file,1u,"catatan",7u,payload,sizeof payload,
   scratch,sizeof scratch,20u,6u,1u)==NUS_FS_NAMESPACE_BATCH_INVALID);
 /* A valid new inode is committed to both metadata ranges. */
 file.metadata.inode_number=2u;file.metadata.type=NUS_FS_NODE_REGULAR;
 file.metadata.permissions=0644u;
 assert(nus_fs_namespace_create_journaled_durable(&durable,1u,2u,2u,4u,2u,
   &it,&dt,cis,12u,cde,16u,&file,1u,"catatan",7u,payload,sizeof payload,
   scratch,sizeof scratch,20u,6u,2u)==NUS_FS_NAMESPACE_BATCH_OK);
 assert(it.count==2u&&dt.count==1u&&nus_fs_directory_find(&dt,1u,"catatan",7u));
 /* Create a second file so the pending-journal check still has a live target. */
 file.metadata.inode_number=3u;
 assert(nus_fs_namespace_create_journaled_durable(&durable,1u,2u,2u,4u,2u,
   &it,&dt,cis,12u,cde,16u,&file,1u,"keep",4u,payload,sizeof payload,
   scratch,sizeof scratch,20u,6u,3u)==NUS_FS_NAMESPACE_BATCH_OK);
 assert(it.count==3u&&dt.count==2u&&nus_fs_directory_find(&dt,1u,"keep",4u));
 /* Successful unlink atomically removes the name and inode from live tables. */
 assert(nus_fs_namespace_unlink_journaled_durable(&durable,1u,2u,2u,4u,2u,
   &it,&dt,cis,12u,cde,16u,1u,"catatan",7u,payload,sizeof payload,
   scratch,sizeof scratch,20u,6u,4u)==NUS_FS_NAMESPACE_BATCH_OK);
 assert(it.count==2u&&dt.count==1u&&!nus_fs_directory_find(&dt,1u,"catatan",7u));
 for(size_t i=0u;i<it.capacity;++i)
  assert(!it.slots[i].occupied||it.slots[i].inode.metadata.inode_number!=2u);
 /* Root cannot be unlinked even if an alias is present in the directory. */
 assert(nus_fs_directory_insert(&dt,1u,1u,"root-alias",10u)==NUS_FS_DIR_OK);
 assert(nus_fs_namespace_unlink_journaled_durable(&durable,1u,2u,2u,4u,2u,
   &it,&dt,cis,12u,cde,16u,1u,"root-alias",10u,payload,sizeof payload,
   scratch,sizeof scratch,20u,6u,5u)==NUS_FS_NAMESPACE_BATCH_NAMESPACE);
 assert(it.count==2u&&dt.count==2u);
 assert(nus_fs_directory_remove(&dt,1u,"root-alias",10u)==NUS_FS_DIR_OK);
 /* Failure after durable COMMITTED header must not publish either RAM table. */
 d.fail_flush=2u;d.flushes=0u;
 file.metadata.inode_number=4u;
 assert(nus_fs_namespace_create_journaled_durable(&durable,1u,2u,2u,4u,2u,
   &it,&dt,cis,12u,cde,16u,&file,1u,"gagal",5u,payload,sizeof payload,
   scratch,sizeof scratch,20u,6u,6u)==NUS_FS_NAMESPACE_BATCH_STORAGE);
 assert(it.count==2u&&dt.count==1u&&!nus_fs_directory_find(&dt,1u,"gagal",5u));
 d.fail_flush=0u;d.flushes=0u;
 /* A new transaction cannot overwrite the pending journal; recovery is caller's mount duty. */
 assert(nus_fs_namespace_unlink_journaled_durable(&durable,1u,2u,2u,4u,2u,
   &it,&dt,cis,12u,cde,16u,1u,"keep",4u,payload,sizeof payload,
   scratch,sizeof scratch,20u,6u,7u)==NUS_FS_NAMESPACE_BATCH_STORAGE);
 return 0;
}
