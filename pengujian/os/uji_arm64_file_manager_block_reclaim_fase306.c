/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-block-reclaim-v1.h"
#include <assert.h>
#include <string.h>
typedef struct mock{unsigned calls;int fail;uint8_t saved[8];}mock_t;
static int rd(void*c,uint64_t o,void*p,size_t n){(void)c;(void)o;memset(p,0,n);return 0;}
static int wr(void*c,uint64_t o,const void*p,size_t n){(void)c;(void)o;(void)p;(void)n;return 0;}
static int fl(void*c){(void)c;return 0;}
static int save(void*c,const uint8_t*p,size_t n){mock_t*m=c;m->calls++;if(m->fail)return -1;memcpy(m->saved,p,n);return 0;}
int main(void){mock_t m;nusantara_arm64_fm_storage_device_t d;nusantara_arm64_fm_block_allocator_t a;uint8_t map[8],scratch[8];uint64_t x,y,b[2];memset(&m,0,sizeof(m));d.context=&m;d.capacity_bytes=4096;d.read=rd;d.write=wr;d.flush=fl;
 assert(nusantara_arm64_fm_allocator_init_v1(&a,&d,map,8,64,64,4)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&x)==NUSANTARA_ARM64_FM_ALLOC_OK);assert(nusantara_arm64_fm_block_alloc_v1(&a,&y)==NUSANTARA_ARM64_FM_ALLOC_OK);b[0]=x;b[1]=y;
 assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,2,scratch,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_OK);assert(m.calls==1);
 assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,2,scratch,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_ALREADY_FREE);
 b[1]=x;assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,2,scratch,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_DUPLICATE_BLOCK);
 b[0]=0;assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,1,scratch,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_RESERVED_BLOCK);
 b[0]=64;assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,1,scratch,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_RANGE_ERROR);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&x)==NUSANTARA_ARM64_FM_ALLOC_OK);b[0]=x;m.fail=1;
 assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,1,scratch,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_COMMIT_FAILED);assert((map[x/8]&(uint8_t)(1u<<(x%8)))!=0);
 m.fail=0;assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,1,scratch,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_OK);assert((map[x/8]&(uint8_t)(1u<<(x%8)))==0);
 assert(nusantara_arm64_fm_reclaim_blocks_v1(&a,b,1,map,8,save,&m)==NUSANTARA_ARM64_FM_RECLAIM_INVALID_ARGUMENT);return 0;}
