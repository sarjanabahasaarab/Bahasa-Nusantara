/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-bitmap-persistence-v1.h"
#include <assert.h>
#include <string.h>
typedef struct memory_device {uint8_t bytes[8192];int fail_read,fail_write,fail_flush;unsigned flushes;} memory_device_t;
static int rd(void *c,uint64_t o,void *p,size_t n){memory_device_t *m=c;if(m->fail_read)return -1;memcpy(p,m->bytes+(size_t)o,n);return 0;}
static int wr(void *c,uint64_t o,const void *p,size_t n){memory_device_t *m=c;if(m->fail_write)return -1;memcpy(m->bytes+(size_t)o,p,n);return 0;}
static int fl(void *c){memory_device_t *m=c;if(m->fail_flush)return -1;++m->flushes;return 0;}
int main(void){
 memory_device_t m={{0},0,0,0,0};nusantara_arm64_fm_storage_device_t d={&m,sizeof(m.bytes),rd,wr,fl};
 nusantara_arm64_fm_superblock_t sb={128u,64u,2u,2u,1u,1u};
 uint8_t map[8]={0},loaded[8]={0},scratch[128];unsigned i;
 assert(nusantara_arm64_fm_superblock_format_v1(&d,&sb)==NUSANTARA_ARM64_FM_SB_OK);
 assert(nusantara_arm64_fm_bitmap_save_v1(&d,&sb,map,sizeof(map),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_OK);
 assert(m.flushes==2u);
 for(i=0;i<8u;++i)loaded[i]=0xffu;
 assert(nusantara_arm64_fm_bitmap_load_v1(&d,&sb,loaded,sizeof(loaded),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_OK);
 assert((loaded[0]&0x0fu)==0x0fu);
 assert(nusantara_arm64_fm_block_alloc_v1==nusantara_arm64_fm_block_alloc_v1); /* compile-time API visibility */
 loaded[4]|=0x08u;
 assert(nusantara_arm64_fm_bitmap_save_v1(&d,&sb,loaded,sizeof(loaded),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_OK);
 memset(loaded,0,sizeof(loaded));
 assert(nusantara_arm64_fm_bitmap_load_v1(&d,&sb,loaded,sizeof(loaded),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_OK);
 assert((loaded[4]&0x08u)!=0u);
 m.bytes[256]&=(uint8_t)~0x04u;
 assert(nusantara_arm64_fm_bitmap_load_v1(&d,&sb,loaded,sizeof(loaded),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_CORRUPT);
 m.fail_read=1;
 assert(nusantara_arm64_fm_bitmap_load_v1(&d,&sb,loaded,sizeof(loaded),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_STORAGE_ERROR);
 m.fail_read=0;m.fail_write=1;
 assert(nusantara_arm64_fm_bitmap_save_v1(&d,&sb,loaded,sizeof(loaded),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_STORAGE_ERROR);
 m.fail_write=0;m.fail_flush=1;
 assert(nusantara_arm64_fm_bitmap_save_v1(&d,&sb,loaded,sizeof(loaded),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_STORAGE_ERROR);
 assert(nusantara_arm64_fm_bitmap_load_v1(&d,&sb,loaded,1u,scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_BITMAP_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_bitmap_load_v1(&d,&sb,loaded,sizeof(loaded),scratch,8u)==NUSANTARA_ARM64_FM_BITMAP_INVALID_ARGUMENT);
 return 0;
}
