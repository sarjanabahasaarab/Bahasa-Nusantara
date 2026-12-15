/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-journal-v1.h"
#include <assert.h>
#include <string.h>
typedef struct memdev{uint8_t bytes[4096];int fail_read,fail_write,fail_flush;unsigned flushes;}memdev_t;
static int rd(void*c,uint64_t o,void*p,size_t n){memdev_t*m=c;if(m->fail_read)return -1;memcpy(p,m->bytes+(size_t)o,n);return 0;}
static int wr(void*c,uint64_t o,const void*p,size_t n){memdev_t*m=c;if(m->fail_write)return -1;memcpy(m->bytes+(size_t)o,p,n);return 0;}
static int fl(void*c){memdev_t*m=c;if(m->fail_flush)return -1;++m->flushes;return 0;}
static void put32(uint8_t*p,uint32_t v){unsigned i;for(i=0;i<4u;++i)p[i]=(uint8_t)(v>>(8u*i));}
static void put64(uint8_t*p,uint64_t v){unsigned i;for(i=0;i<8u;++i)p[i]=(uint8_t)(v>>(8u*i));}
static uint32_t crc32(const uint8_t*p,size_t n){uint32_t c=0xffffffffu;size_t i;unsigned b;for(i=0;i<n;++i){c^=p[i];for(b=0;b<8u;++b)c=(c&1u)?(c>>1)^0xedb88320u:c>>1;}return c^0xffffffffu;}
int main(void){
 memdev_t m={{0},0,0,0,0};nusantara_arm64_fm_storage_device_t d={&m,sizeof(m.bytes),rd,wr,fl};
 uint8_t scratch[256],payload[16];const uint64_t journal=512u,target=1024u;
 put64(payload,target);memcpy(payload+8,"NUSANTAR",8u);
 assert(nusantara_arm64_fm_journal_recover_v1(&d,journal,256u,scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING);
 assert(nusantara_arm64_fm_journal_commit_v1(&d,journal,256u,1u,payload,sizeof(payload),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_OK);
 assert(memcmp(m.bytes+target,"NUSANTAR",8u)==0);
 assert(nusantara_arm64_fm_journal_recover_v1(&d,journal,256u,scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING);
 /* Simulate power loss after the durable journal record, before target write. */
 memset(m.bytes+target,0,8u);memset(scratch,0,sizeof(scratch));
 memcpy(scratch,"NUSJNL01",8u);put32(scratch+8,1u);put32(scratch+12,1u);
 put64(scratch+16,2u);put64(scratch+24,target);put32(scratch+32,8u);
 memcpy(scratch+40,"NUSANTAR",8u);put32(scratch+36,crc32(scratch,48u));
 assert(nusantara_arm64_fm_storage_write_v1(&d,journal,scratch,48u)==NUSANTARA_ARM64_FM_STORAGE_OK);
 assert(nusantara_arm64_fm_storage_flush_v1(&d)==NUSANTARA_ARM64_FM_STORAGE_OK);
 assert(nusantara_arm64_fm_journal_recover_v1(&d,journal,256u,scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_OK);
 assert(memcmp(m.bytes+target,"NUSANTAR",8u)==0);
 assert(nusantara_arm64_fm_journal_recover_v1(&d,journal,256u,scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING);
 m.fail_read=1;
 assert(nusantara_arm64_fm_journal_recover_v1(&d,journal,256u,scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR);
 m.fail_read=0;m.fail_write=1;
 assert(nusantara_arm64_fm_journal_commit_v1(&d,journal,256u,3u,payload,sizeof(payload),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR);
 m.fail_write=0;
 assert(nusantara_arm64_fm_journal_commit_v1(&d,journal,256u,4u,payload,sizeof(payload),scratch,16u)==NUSANTARA_ARM64_FM_JOURNAL_RANGE_ERROR);
 assert(nusantara_arm64_fm_journal_commit_v1(&d,journal,256u,4u,payload,8u,scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_journal_commit_v1(&d,4000u,256u,4u,payload,sizeof(payload),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_JOURNAL_RANGE_ERROR);
 return 0;
}
