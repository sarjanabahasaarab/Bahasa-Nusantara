#include "../../src/runtime/os/components/09-filesystem-journal.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define BS 512u
#define NB 16u
typedef struct { uint8_t data[BS*NB]; int fail_lba; } disk_t;
static int rd(void *c,uint64_t l,uint64_t n,void *p) {
 disk_t*d=c; if(l>NB||n>NB-l)return -1; memcpy(p,d->data+(size_t)l*BS,(size_t)n*BS); return 0;
}
static int wr(void *c,uint64_t l,uint64_t n,const void *p) {
 disk_t*d=c; if((int)l==d->fail_lba||l>NB||n>NB-l)return -1;
 memcpy(d->data+(size_t)l*BS,p,(size_t)n*BS); return 0;
}
int main(void) {
 disk_t disk; memset(&disk,0,sizeof disk); disk.fail_lba=-1;
 nus_block_device dev={&disk,NB,BS,rd,wr};
 uint8_t payload[BS*2],scratch[BS*2]; uint64_t replayed=0u;
 memset(payload,0x5a,sizeof payload);
 assert(nus_fs_journal_commit(&dev,1u,4u,8u,2u,payload,sizeof payload,7u,scratch,sizeof scratch)==NUS_FS_JOURNAL_OK);
 assert(memcmp(disk.data+8u*BS,payload,sizeof payload)==0);
 assert(nus_fs_journal_recover(&dev,1u,4u,scratch,sizeof scratch,&replayed)==NUS_FS_JOURNAL_OK);
 assert(replayed==0u);
 /* Simulate power loss after COMMITTED header, before home metadata write. */
 disk.fail_lba=8;
 assert(nus_fs_journal_commit(&dev,1u,4u,8u,2u,payload,sizeof payload,8u,scratch,sizeof scratch)==NUS_FS_JOURNAL_DEVICE);
 disk.fail_lba=-1;
 memset(disk.data+8u*BS,0,sizeof payload);
 assert(nus_fs_journal_recover(&dev,1u,4u,scratch,sizeof scratch,&replayed)==NUS_FS_JOURNAL_OK);
 assert(replayed==8u && memcmp(disk.data+8u*BS,payload,sizeof payload)==0);
 assert(nus_fs_journal_recover(&dev,1u,4u,scratch,sizeof scratch,&replayed)==NUS_FS_JOURNAL_OK);
 assert(replayed==0u);
 assert(nus_fs_journal_commit(&dev,1u,4u,2u,1u,payload,BS,9u,scratch,sizeof scratch)==NUS_FS_JOURNAL_RANGE);
 /* Corrupt the payload of a still-committed transaction. */
 disk.fail_lba=8;
 assert(nus_fs_journal_commit(&dev,1u,4u,8u,2u,payload,sizeof payload,10u,scratch,sizeof scratch)==NUS_FS_JOURNAL_DEVICE);
 disk.fail_lba=-1;
 disk.data[2u*BS]^=1u;
 memset(disk.data+8u*BS,0,sizeof payload);
 assert(nus_fs_journal_recover(&dev,1u,4u,scratch,sizeof scratch,&replayed)==NUS_FS_JOURNAL_CORRUPT);
 assert(disk.data[8u*BS]==0u);
 return 0;
}
