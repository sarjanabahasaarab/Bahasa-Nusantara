#include "../../src/runtime/os/components/09-filesystem-namespace-io.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define BS 512u
#define NB 32u
#define META_BLOCKS 11u
#define JOURNAL_BLOCKS 12u
typedef struct { uint8_t bytes[BS*NB]; int fail_lba; int flush_count; int fail_flush_at; } disk_t;
static int rd(void *ctx,uint64_t l,uint64_t n,void *out) {
 disk_t*d=(disk_t*)ctx; if(l>NB||n>NB-l)return -1;
 memcpy(out,d->bytes+(size_t)l*BS,(size_t)n*BS); return 0;
}
static int wr(void *ctx,uint64_t l,uint64_t n,const void *in) {
 disk_t*d=(disk_t*)ctx; if((int)l==d->fail_lba||l>NB||n>NB-l)return -1;
 memcpy(d->bytes+(size_t)l*BS,in,(size_t)n*BS); return 0;
}
static int flush_disk(void *ctx) { disk_t *d=(disk_t*)ctx; ++d->flush_count; return d->fail_flush_at!=0 && d->flush_count==d->fail_flush_at ? -1 : 0; }
int main(void) {
 disk_t d; nus_block_device dev; nus_fs_journal_durable_device durable; nus_fs_inode_slot is[2];
 nus_fs_inode_table it;
 nus_fs_metadata root={1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY};
 nus_fs_metadata file={2u,1u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR};
 nus_fs_directory_entry es[8],cs[8],ls[8]; nus_fs_directory_table dirs,loaded;
 uint8_t payload[BS*META_BLOCKS],scratch[BS],recovery[BS*META_BLOCKS]; uint64_t seq=0u;
 memset(&d,0,sizeof d); d.fail_lba=-1;
 dev.context=&d;dev.total_blocks=NB;dev.block_size=BS;dev.read_blocks=rd;dev.write_blocks=wr;
 durable.device=&dev;durable.flush_context=&d;durable.flush=flush_disk;
 assert(nus_fs_inode_table_init(&it,is,2u)==NUS_FS_INODE_OK);
 assert(nus_fs_inode_table_insert(&it,&root)==NUS_FS_INODE_OK);
 assert(nus_fs_inode_table_insert(&it,&file)==NUS_FS_INODE_OK);
 assert(nus_fs_directory_table_init(&dirs,es,8u)==NUS_FS_DIR_OK);
 assert(nus_fs_directory_insert(&dirs,1u,2u,"lama",4u)==NUS_FS_DIR_OK);
 assert(nus_fs_directory_table_init(&loaded,ls,8u)==NUS_FS_DIR_OK);
 assert(nus_fs_namespace_rename_journaled(&dev,4u,&it,&dirs,cs,8u,
   payload,sizeof payload,scratch,sizeof scratch,16u,JOURNAL_BLOCKS,1u,
   1u,"lama",4u,"baru",4u)==NUS_FS_NAMESPACE_IO_OK);
 assert(nus_fs_directory_find(&dirs,1u,"baru",4u)!=0);
 assert(nus_fs_directory_records_load(&dev,4u,META_BLOCKS,&it,&loaded,
   recovery,sizeof recovery,&seq)==NUS_FS_DIR_IO_OK);
 assert(nus_fs_directory_find(&loaded,1u,"baru",4u)!=0);
 assert(nus_fs_journal_recover(&dev,16u,JOURNAL_BLOCKS,scratch,sizeof scratch,&seq)==NUS_FS_JOURNAL_OK);
 assert(seq==0u);
 d.fail_lba=4;
 assert(nus_fs_namespace_rename_journaled(&dev,4u,&it,&dirs,cs,8u,
   payload,sizeof payload,scratch,sizeof scratch,16u,JOURNAL_BLOCKS,2u,
   1u,"baru",4u,"pulih",5u)==NUS_FS_NAMESPACE_IO_STORAGE);
 assert(nus_fs_directory_find(&dirs,1u,"baru",4u)!=0);
 assert(nus_fs_directory_find(&dirs,1u,"pulih",5u)==0);
 d.fail_lba=-1;
 assert(nus_fs_journal_recover(&dev,16u,JOURNAL_BLOCKS,recovery,sizeof recovery,&seq)==NUS_FS_JOURNAL_OK);
 assert(seq==2u);
 assert(nus_fs_directory_records_load(&dev,4u,META_BLOCKS,&it,&loaded,
   recovery,sizeof recovery,&seq)==NUS_FS_DIR_IO_OK);
 assert(nus_fs_directory_find(&loaded,1u,"pulih",5u)!=0);

 /* Durable rename flushes every redo protocol boundary. */
 d.flush_count=0; d.fail_flush_at=0;
 assert(nus_fs_namespace_rename_journaled_durable(&durable,4u,&it,&dirs,cs,8u,
   payload,sizeof payload,recovery,sizeof recovery,16u,JOURNAL_BLOCKS,3u,
   1u,"pulih",5u,"awet",4u)==NUS_FS_NAMESPACE_IO_OK);
 assert(d.flush_count==4);
 assert(nus_fs_directory_find(&dirs,1u,"awet",4u)!=0);

 /* Failed flush after COMMITTED leaves live RAM unchanged and recoverable. */
 d.flush_count=0; d.fail_flush_at=2;
 assert(nus_fs_namespace_rename_journaled_durable(&durable,4u,&it,&dirs,cs,8u,
   payload,sizeof payload,recovery,sizeof recovery,16u,JOURNAL_BLOCKS,4u,
   1u,"awet",4u,"gagal",5u)==NUS_FS_NAMESPACE_IO_STORAGE);
 assert(d.flush_count==2);
 assert(nus_fs_directory_find(&dirs,1u,"awet",4u)!=0);
 assert(nus_fs_directory_find(&dirs,1u,"gagal",5u)==0);

 d.flush_count=0; d.fail_flush_at=0;
 assert(nus_fs_journal_recover_durable(&durable,16u,JOURNAL_BLOCKS,
   recovery,sizeof recovery,&seq)==NUS_FS_JOURNAL_OK);
 assert(seq==4u && d.flush_count==2);
 assert(nus_fs_directory_records_load(&dev,4u,META_BLOCKS,&it,&loaded,
   recovery,sizeof recovery,&seq)==NUS_FS_DIR_IO_OK);
 assert(nus_fs_directory_find(&loaded,1u,"gagal",5u)!=0);
 return 0;
}
