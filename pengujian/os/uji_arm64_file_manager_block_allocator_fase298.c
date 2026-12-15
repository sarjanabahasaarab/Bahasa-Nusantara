/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-block-allocator-v1.h"
#include <assert.h>
#include <string.h>
typedef struct memdev { unsigned char bytes[256]; } memdev_t;
static int rd(void *c,uint64_t o,void *p,size_t n){memcpy(p,((memdev_t *)c)->bytes+(size_t)o,n);return 0;}
static int wr(void *c,uint64_t o,const void *p,size_t n){memcpy(((memdev_t *)c)->bytes+(size_t)o,p,n);return 0;}
static int fl(void *c){(void)c;return 0;}
int main(void){
 memdev_t m={{0}};nusantara_arm64_fm_storage_device_t d={&m,sizeof(m.bytes),rd,wr,fl};
 nusantara_arm64_fm_block_allocator_t a;uint8_t map[2];uint64_t b0,b1,b2;
 unsigned char in[16],out[16];size_t i;
 for(i=0;i<sizeof(in);++i)in[i]=(unsigned char)(i+1u);
 assert(nusantara_arm64_fm_allocator_init_v1(&a,&d,map,sizeof(map),16u,16u,2u)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&b0)==NUSANTARA_ARM64_FM_ALLOC_OK&&b0==2u);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&b1)==NUSANTARA_ARM64_FM_ALLOC_OK&&b1==3u);
 assert(nusantara_arm64_fm_block_free_v1(&a,0u)==NUSANTARA_ARM64_FM_ALLOC_RESERVED);
 assert(nusantara_arm64_fm_block_write_v1(&a,b0,in)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_block_read_v1(&a,b0,out)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(memcmp(in,out,sizeof(in))==0);
 assert(nusantara_arm64_fm_block_free_v1(&a,b0)==NUSANTARA_ARM64_FM_ALLOC_OK);
 assert(nusantara_arm64_fm_block_free_v1(&a,b0)==NUSANTARA_ARM64_FM_ALLOC_ALREADY_FREE);
 assert(nusantara_arm64_fm_block_read_v1(&a,b0,out)==NUSANTARA_ARM64_FM_ALLOC_OUT_OF_RANGE);
 assert(nusantara_arm64_fm_block_alloc_v1(&a,&b2)==NUSANTARA_ARM64_FM_ALLOC_OK&&b2==b0);
 assert(nusantara_arm64_fm_block_free_v1(&a,16u)==NUSANTARA_ARM64_FM_ALLOC_OUT_OF_RANGE);
 assert(nusantara_arm64_fm_allocator_init_v1(&a,&d,map,1u,16u,16u,2u)==NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_allocator_init_v1(&a,&d,map,sizeof(map),32u,16u,2u)==NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT);
 return 0;
}
