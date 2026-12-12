/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-block-reclaim-v1.h"
#include <string.h>
static int bit(const uint8_t*p,uint64_t n){return(p[(size_t)(n/8u)]&(uint8_t)(1u<<(unsigned)(n%8u)))!=0u;}
static void clear(uint8_t*p,uint64_t n){p[(size_t)(n/8u)]&=(uint8_t)~(uint8_t)(1u<<(unsigned)(n%8u));}
nusantara_arm64_fm_reclaim_status_t nusantara_arm64_fm_reclaim_blocks_v1(nusantara_arm64_fm_block_allocator_t*a,const uint64_t*b,size_t n,uint8_t*s,size_t sn,nusantara_arm64_fm_reclaim_commit_fn_v1 fn,void*ctx){
 size_t i,j,need;
 if(!a||!a->bitmap||!b||n==0u||!s||!fn||s==a->bitmap||a->total_blocks==0u||a->reserved_blocks>a->total_blocks)return NUSANTARA_ARM64_FM_RECLAIM_INVALID_ARGUMENT;
 need=(size_t)(a->total_blocks/8u+(a->total_blocks%8u!=0u));
 if(need>a->bitmap_bytes||sn<need)return NUSANTARA_ARM64_FM_RECLAIM_NO_SCRATCH;
 for(i=0;i<n;i++){
  if(b[i]>=a->total_blocks)return NUSANTARA_ARM64_FM_RECLAIM_RANGE_ERROR;
  if(b[i]<a->reserved_blocks)return NUSANTARA_ARM64_FM_RECLAIM_RESERVED_BLOCK;
  for(j=0;j<i;j++)if(b[j]==b[i])return NUSANTARA_ARM64_FM_RECLAIM_DUPLICATE_BLOCK;
  if(!bit(a->bitmap,b[i]))return NUSANTARA_ARM64_FM_RECLAIM_ALREADY_FREE;
 }
 memcpy(s,a->bitmap,need);for(i=0;i<n;i++)clear(s,b[i]);
 if(fn(ctx,s,need)!=0)return NUSANTARA_ARM64_FM_RECLAIM_COMMIT_FAILED;
 memcpy(a->bitmap,s,need);return NUSANTARA_ARM64_FM_RECLAIM_OK;
}
