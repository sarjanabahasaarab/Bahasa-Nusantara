#include "../../src/runtime/os/components/09-filesystem-journal-batch.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define BS 512u
#define NB 40u
typedef struct { uint8_t b[BS*NB]; int fail_lba; unsigned flushes; unsigned fail_flush; } disk;
static int rd(void*c,uint64_t l,uint64_t n,void*out){disk*d=c;if(l>NB||n>NB-l)return -1;memcpy(out,d->b+(size_t)l*BS,(size_t)n*BS);return 0;}
static int wr(void*c,uint64_t l,uint64_t n,const void*in){disk*d=c;if((int)l==d->fail_lba||l>NB||n>NB-l)return -1;memcpy(d->b+(size_t)l*BS,in,(size_t)n*BS);return 0;}
static int fl(void*c){disk*d=c;++d->flushes;return d->fail_flush&&d->flushes==d->fail_flush?-1:0;}
int main(void){
 disk d; nus_block_device dev; nus_fs_journal_durable_device durable;
 nus_fs_journal_target t[2]={{4u,2u,0u},{9u,1u,2u}};
 uint8_t payload[BS*3u],header[BS],replay[BS*3u]; uint64_t seq=0u;
 memset(&d,0,sizeof d);d.fail_lba=-1;
 dev.context=&d;dev.total_blocks=NB;dev.block_size=BS;dev.read_blocks=rd;dev.write_blocks=wr;
 durable.device=&dev;durable.flush_context=&d;durable.flush=fl;
 memset(payload,0x31,BS*2u);memset(payload+BS*2u,0x72,BS);
 assert(nus_fs_journal_batch_commit_durable(&durable,20u,5u,t,2u,payload,sizeof payload,7u,header,sizeof header)==NUS_FS_JOURNAL_OK);
 assert(d.flushes==4u&&memcmp(d.b+4u*BS,payload,BS*2u)==0&&memcmp(d.b+9u*BS,payload+2u*BS,BS)==0);
 /* Unknown non-zero journal headers are corruption, not empty slots. */
 memset(d.b+20u*BS,0xA7,BS);
 d.flushes=0u;
 assert(nus_fs_journal_batch_commit_durable(&durable,20u,5u,t,2u,
     payload,sizeof payload,71u,header,sizeof header)==NUS_FS_JOURNAL_CORRUPT);
 assert(d.flushes==0u&&d.b[4u*BS]==payload[0]);
 memset(d.b+20u*BS,0,BS);
 /* New transaction interrupted after COMMITTED: no home target is written. */
 memset(d.b+4u*BS,0x11,BS*2u);memset(d.b+9u*BS,0x22,BS);
 d.flushes=0u;d.fail_flush=2u;
 assert(nus_fs_journal_batch_commit_durable(&durable,20u,5u,t,2u,payload,sizeof payload,8u,header,sizeof header)==NUS_FS_JOURNAL_DEVICE);
 assert(d.b[4u*BS]==0x11u&&d.b[9u*BS]==0x22u);
 d.fail_flush=0u;d.flushes=0u;
 d.b[20u*BS+150u]=1u;
 assert(nus_fs_journal_batch_recover_durable(&durable,20u,5u,replay,
     sizeof replay,header,sizeof header,&seq)==NUS_FS_JOURNAL_CORRUPT);
 assert(d.b[4u*BS]==0x11u&&d.b[9u*BS]==0x22u);
 d.b[20u*BS+150u]=0u;
 assert(nus_fs_journal_batch_recover_durable(&durable,20u,5u,replay,sizeof replay,header,sizeof header,&seq)==NUS_FS_JOURNAL_OK);
 assert(seq==8u&&d.b[4u*BS]==0x31u&&d.b[9u*BS]==0x72u);
 /* Overlap with journal and target-to-target overlap are rejected. */
 t[0].target_lba=21u;
 assert(nus_fs_journal_batch_commit_durable(&durable,20u,5u,t,2u,payload,sizeof payload,9u,header,sizeof header)==NUS_FS_JOURNAL_RANGE);
 t[0].target_lba=4u;t[1].target_lba=5u;
 assert(nus_fs_journal_batch_commit_durable(&durable,20u,5u,t,2u,payload,sizeof payload,9u,header,sizeof header)==NUS_FS_JOURNAL_RANGE);

 /* Simulate a crash after COMMITTED with a target outside the mount allowlist. */
 t[0].target_lba=4u;t[1].target_lba=9u;
 memset(d.b+4u*BS,0xA1,BS*2u);memset(d.b+9u*BS,0xA2,BS);
 d.fail_lba=4;d.flushes=0u;
 assert(nus_fs_journal_batch_commit_durable(&durable,20u,5u,t,2u,payload,sizeof payload,10u,header,sizeof header)==NUS_FS_JOURNAL_DEVICE);
 d.fail_lba=-1;
 {
   const nus_fs_journal_range restricted[1]={{4u,2u}};
   assert(nus_fs_journal_batch_recover_durable_scoped(&durable,20u,5u,
       restricted,1u,replay,sizeof replay,header,sizeof header,&seq)==NUS_FS_JOURNAL_CORRUPT);
   assert(d.b[4u*BS]==0xA1u&&d.b[9u*BS]==0xA2u);
 }
 {
   const nus_fs_journal_range allowed[2]={{4u,2u},{9u,1u}};
   assert(nus_fs_journal_batch_recover_durable_scoped(&durable,20u,5u,
       allowed,2u,replay,sizeof replay,header,sizeof header,&seq)==NUS_FS_JOURNAL_OK);
   assert(seq==10u&&d.b[4u*BS]==0x31u&&d.b[9u*BS]==0x72u);
 }
 return 0;
}
