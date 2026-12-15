/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-file-extents-v1.h"
#include <string.h>
static int allocated(const nusantara_arm64_fm_block_allocator_t*a,uint64_t b){
 return (a->bitmap[(size_t)(b/8u)]&(uint8_t)(1u<<(unsigned)(b%8u)))!=0u;
}
static size_t file_index(const nusantara_arm64_fm_store_t*s,const char*p){
 size_t i;for(i=0;i<s->count;i++)if(strcmp(s->entries[i].path,p)==0)return i;return s->count;
}
static size_t map_index(const nusantara_arm64_fm_file_extent_map_t*m,const char*p){
 size_t i;for(i=0;i<m->count;i++)if(strcmp(m->entries[i].path,p)==0)return i;return m->count;
}
static int overlaps(uint64_t a,uint64_t an,uint64_t b,uint64_t bn){
 return a<b+bn&&b<a+an;
}
nusantara_arm64_fm_extent_status_t nusantara_arm64_fm_file_extents_init_v1(
 nusantara_arm64_fm_file_extents_t*t,nusantara_arm64_fm_file_extent_map_t*m,
 const nusantara_arm64_fm_store_t*s,const nusantara_arm64_fm_block_allocator_t*a,
 nusantara_arm64_fm_extent_commit_fn_v1 fn,void*ctx){
 if(!t||!m||!s||!a||!a->bitmap||a->block_size==0u||!fn||
    m->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return NUSANTARA_ARM64_FM_EXTENT_INVALID_ARGUMENT;
 t->map=m;t->metadata=s;t->allocator=a;t->commit=fn;t->context=ctx;return NUSANTARA_ARM64_FM_EXTENT_OK;
}
nusantara_arm64_fm_extent_status_t nusantara_arm64_fm_file_extent_register_v1(
 nusantara_arm64_fm_file_extents_t*t,const char*p,const nusantara_arm64_fm_extent_t*x,size_t n){
 nusantara_arm64_fm_file_extent_map_t candidate;size_t fi,i,j,k;uint64_t total=0,needed;
 if(!t||!t->map||!t->metadata||!t->allocator||!t->commit||!p||
    (n!=0u&&!x)||n>NUSANTARA_ARM64_FM_EXTENT_MAX)return NUSANTARA_ARM64_FM_EXTENT_INVALID_ARGUMENT;
 fi=file_index(t->metadata,p);if(fi==t->metadata->count)return NUSANTARA_ARM64_FM_EXTENT_FILE_NOT_FOUND;
 if(t->metadata->entries[fi].kind!=NUSANTARA_ARM64_FM_FILE)return NUSANTARA_ARM64_FM_EXTENT_NOT_FILE;
 if(map_index(t->map,p)<t->map->count)return NUSANTARA_ARM64_FM_EXTENT_ALREADY_MAPPED;
 needed=t->metadata->entries[fi].size_bytes/t->allocator->block_size+
        (t->metadata->entries[fi].size_bytes%t->allocator->block_size!=0u);
 for(i=0;i<n;i++){
  if(x[i].block_count==0u||x[i].first_block>=t->allocator->total_blocks||
     x[i].block_count>t->allocator->total_blocks-x[i].first_block)return NUSANTARA_ARM64_FM_EXTENT_RANGE_ERROR;
  if(x[i].first_block<t->allocator->reserved_blocks)return NUSANTARA_ARM64_FM_EXTENT_RANGE_ERROR;
  if(x[i].block_count>UINT64_MAX-total)return NUSANTARA_ARM64_FM_EXTENT_RANGE_ERROR;
  total+=x[i].block_count;
  for(j=0;j<x[i].block_count;j++)if(!allocated(t->allocator,x[i].first_block+j))return NUSANTARA_ARM64_FM_EXTENT_BLOCK_NOT_ALLOCATED;
  for(j=0;j<i;j++)if(overlaps(x[i].first_block,x[i].block_count,x[j].first_block,x[j].block_count))return NUSANTARA_ARM64_FM_EXTENT_OVERLAP;
  for(k=0;k<t->map->count;k++)for(j=0;j<t->map->entries[k].extent_count;j++)
   if(overlaps(x[i].first_block,x[i].block_count,t->map->entries[k].extents[j].first_block,t->map->entries[k].extents[j].block_count))return NUSANTARA_ARM64_FM_EXTENT_OVERLAP;
 }
 if(total!=needed)return NUSANTARA_ARM64_FM_EXTENT_SIZE_MISMATCH;
 if(t->map->count>=NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return NUSANTARA_ARM64_FM_EXTENT_NO_SPACE;
 candidate=*t->map;memset(&candidate.entries[candidate.count],0,sizeof(candidate.entries[0]));
 (void)strncpy(candidate.entries[candidate.count].path,p,NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX-1u);
 candidate.entries[candidate.count].extent_count=n;
 if(n)memcpy(candidate.entries[candidate.count].extents,x,n*sizeof(*x));
 ++candidate.count;
 if(t->commit(t->context,&candidate)!=0)return NUSANTARA_ARM64_FM_EXTENT_COMMIT_FAILED;
 *t->map=candidate;return NUSANTARA_ARM64_FM_EXTENT_OK;
}
nusantara_arm64_fm_extent_status_t nusantara_arm64_fm_file_extent_rename_v1(
 nusantara_arm64_fm_file_extents_t*t,const char*oldp,const char*newp){
 nusantara_arm64_fm_file_extent_map_t candidate;size_t oi,ni;
 if(!t||!t->map||!t->metadata||!t->commit||!oldp||!newp||oldp[0]!='/'||newp[0]!='/')
  return NUSANTARA_ARM64_FM_EXTENT_INVALID_ARGUMENT;
 oi=map_index(t->map,oldp);if(oi==t->map->count)return NUSANTARA_ARM64_FM_EXTENT_FILE_NOT_FOUND;
 ni=file_index(t->metadata,newp);if(ni==t->metadata->count)return NUSANTARA_ARM64_FM_EXTENT_FILE_NOT_FOUND;
 if(t->metadata->entries[ni].kind!=NUSANTARA_ARM64_FM_FILE)return NUSANTARA_ARM64_FM_EXTENT_NOT_FILE;
 if(map_index(t->map,newp)<t->map->count)return NUSANTARA_ARM64_FM_EXTENT_ALREADY_MAPPED;
 candidate=*t->map;memset(candidate.entries[oi].path,0,sizeof(candidate.entries[oi].path));
 (void)strncpy(candidate.entries[oi].path,newp,sizeof(candidate.entries[oi].path)-1u);
 if(t->commit(t->context,&candidate)!=0)return NUSANTARA_ARM64_FM_EXTENT_COMMIT_FAILED;
 *t->map=candidate;return NUSANTARA_ARM64_FM_EXTENT_OK;
}
const nusantara_arm64_fm_file_extent_entry_t *nusantara_arm64_fm_file_extent_find_v1(
 const nusantara_arm64_fm_file_extents_t*t,const char*p){
 size_t i;if(!t||!t->map||!p)return NULL;i=map_index(t->map,p);
 return i<t->map->count?&t->map->entries[i]:NULL;
}
