/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-delete-reclamation-v1.h"
#include <string.h>
static size_t find_file(const nusantara_arm64_fm_store_t*s,const char*p){
 size_t i;for(i=0;i<s->count;i++)if(strcmp(s->entries[i].path,p)==0)return i;return s->count;
}
static size_t find_extent(const nusantara_arm64_fm_file_extent_map_t*m,const char*p){
 size_t i;for(i=0;i<m->count;i++)if(strcmp(m->entries[i].path,p)==0)return i;return m->count;
}
static int is_set(const uint8_t*b,uint64_t n){
 return (b[(size_t)(n/8u)]&(uint8_t)(1u<<(unsigned)(n%8u)))!=0u;
}
static void release_bit(uint8_t*b,uint64_t n){
 b[(size_t)(n/8u)]&=(uint8_t)~(uint8_t)(1u<<(unsigned)(n%8u));
}
static int ranges_overlap(uint64_t a,uint64_t an,uint64_t b,uint64_t bn){
 return a<b+bn&&b<a+an;
}
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_tx_init_v1(
 nusantara_arm64_fm_delete_tx_t*t,nusantara_arm64_fm_store_t*m,
 nusantara_arm64_fm_file_extent_map_t*e,nusantara_arm64_fm_block_allocator_t*a,
 nusantara_arm64_fm_delete_tx_workspace_t*w,uint8_t*s,size_t sn,
 nusantara_arm64_fm_delete_tx_commit_fn_v1 fn,void*ctx){
 size_t need;
 if(!t||!m||!e||!a||!a->bitmap||!w||!s||!fn||a->total_blocks==0u||
    a->reserved_blocks>a->total_blocks||a->block_size==0u||
    m->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||
    e->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||s==a->bitmap)
  return NUSANTARA_ARM64_FM_DELETE_TX_INVALID_ARGUMENT;
 need=(size_t)(a->total_blocks/8u+(a->total_blocks%8u!=0u));
 if(need>a->bitmap_bytes||sn<need)return NUSANTARA_ARM64_FM_DELETE_TX_NO_SCRATCH;
 t->metadata=m;t->extents=e;t->allocator=a;t->workspace=w;t->bitmap_scratch=s;
 t->bitmap_scratch_bytes=sn;t->commit=fn;t->context=ctx;
 return NUSANTARA_ARM64_FM_DELETE_TX_OK;
}
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_file_reclaim_v1(
 nusantara_arm64_fm_delete_tx_t*t,const char*p){
 size_t fi,ei,i,j,k,need;uint64_t total=0;
 nusantara_arm64_fm_store_t*mc;nusantara_arm64_fm_file_extent_map_t*ec;
 nusantara_arm64_fm_block_allocator_t*a;
 if(!t||!t->metadata||!t->extents||!t->allocator||!t->workspace||
    !t->bitmap_scratch||!t->commit||!p||p[0]!='/')
  return NUSANTARA_ARM64_FM_DELETE_TX_INVALID_ARGUMENT;
 mc=&t->workspace->metadata_candidate;ec=&t->workspace->extent_candidate;a=t->allocator;
 fi=find_file(t->metadata,p);if(fi==t->metadata->count)return NUSANTARA_ARM64_FM_DELETE_TX_NOT_FOUND;
 if(t->metadata->entries[fi].kind!=NUSANTARA_ARM64_FM_FILE)return NUSANTARA_ARM64_FM_DELETE_TX_NOT_FILE;
 ei=find_extent(t->extents,p);if(ei==t->extents->count)return NUSANTARA_ARM64_FM_DELETE_TX_NOT_MAPPED;
 if(t->extents->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||
    t->extents->entries[ei].extent_count>NUSANTARA_ARM64_FM_EXTENT_MAX)
  return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
 need=(size_t)(a->total_blocks/8u+(a->total_blocks%8u!=0u));
 if(need>t->bitmap_scratch_bytes||need>a->bitmap_bytes)return NUSANTARA_ARM64_FM_DELETE_TX_NO_SCRATCH;
 for(i=0;i<t->extents->count;i++){
  const nusantara_arm64_fm_file_extent_entry_t *entry=&t->extents->entries[i];
  if(entry->path[0]!='/'||!memchr(entry->path,'\\0',sizeof(entry->path))||
     entry->extent_count>NUSANTARA_ARM64_FM_EXTENT_MAX)
   return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  for(j=0;j<i;j++)if(strcmp(entry->path,t->extents->entries[j].path)==0)
   return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  for(j=0;j<entry->extent_count;j++){
   const nusantara_arm64_fm_extent_t *x=&entry->extents[j];
   if(x->block_count==0u||x->first_block>=a->total_blocks||
      x->block_count>a->total_blocks-x->first_block||
      x->first_block<a->reserved_blocks)
    return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
   for(k=0;k<x->block_count;k++)if(!is_set(a->bitmap,x->first_block+k))
    return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_FREE;
   for(k=0;k<j;k++)if(ranges_overlap(x->first_block,x->block_count,
       entry->extents[k].first_block,entry->extents[k].block_count))
    return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_OVERLAP;
   {size_t q,z;for(q=0;q<i;q++)for(z=0;z<t->extents->entries[q].extent_count;z++)
     if(ranges_overlap(x->first_block,x->block_count,
       t->extents->entries[q].extents[z].first_block,
       t->extents->entries[q].extents[z].block_count))
      return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_OVERLAP;}
  }
 }
 for(i=0;i<t->extents->entries[ei].extent_count;i++){
  const nusantara_arm64_fm_extent_t*x=&t->extents->entries[ei].extents[i];
  if(x->block_count==0u||x->first_block>=a->total_blocks||
     x->block_count>a->total_blocks-x->first_block)return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_RANGE;
  if(x->first_block<a->reserved_blocks)return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_RESERVED;
  if(x->block_count>UINT64_MAX-total)return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_RANGE;
  total+=x->block_count;
  for(j=0;j<x->block_count;j++)if(!is_set(a->bitmap,x->first_block+j))
   return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_FREE;
  for(j=0;j<i;j++)if(ranges_overlap(x->first_block,x->block_count,
      t->extents->entries[ei].extents[j].first_block,
      t->extents->entries[ei].extents[j].block_count))
   return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_OVERLAP;
  for(k=0;k<t->extents->count;k++)if(k!=ei)
   for(j=0;j<t->extents->entries[k].extent_count;j++)
    if(ranges_overlap(x->first_block,x->block_count,
       t->extents->entries[k].extents[j].first_block,
       t->extents->entries[k].extents[j].block_count))
     return NUSANTARA_ARM64_FM_DELETE_TX_BLOCK_OVERLAP;
 }
 if(total!=t->metadata->entries[fi].size_bytes/a->block_size+
           (t->metadata->entries[fi].size_bytes%a->block_size!=0u))
  return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
 *mc=*t->metadata;
 if(nusantara_arm64_fm_delete_file_reclaim_v1(mc,p)!=NUSANTARA_ARM64_FM_OK)
  return NUSANTARA_ARM64_FM_DELETE_TX_METADATA_ERROR;
 *ec=*t->extents;
 if(ei+1u<ec->count)memmove(&ec->entries[ei],&ec->entries[ei+1u],
   (ec->count-ei-1u)*sizeof(ec->entries[0]));
 --ec->count;memset(&ec->entries[ec->count],0,sizeof(ec->entries[0]));
 memcpy(t->bitmap_scratch,a->bitmap,need);
 for(i=0;i<t->extents->entries[ei].extent_count;i++){
  const nusantara_arm64_fm_extent_t*x=&t->extents->entries[ei].extents[i];
  for(j=0;j<x->block_count;j++)release_bit(t->bitmap_scratch,x->first_block+j);
 }
 if(t->commit(t->context,mc,ec,t->bitmap_scratch,need)!=0)
  return NUSANTARA_ARM64_FM_DELETE_TX_COMMIT_FAILED;
 *t->metadata=*mc;*t->extents=*ec;memcpy(a->bitmap,t->bitmap_scratch,need);
 return NUSANTARA_ARM64_FM_DELETE_TX_OK;
}
