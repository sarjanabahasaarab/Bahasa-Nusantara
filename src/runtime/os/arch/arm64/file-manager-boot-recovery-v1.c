/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-boot-recovery-v1.h"
#include <string.h>
static size_t path_len(const char *p,size_t cap){size_t n=0;while(n<cap&&p[n])n++;return n;}
static int bit_get(const uint8_t *b,uint64_t n){return (b[n/8u]>>(n%8u))&1u;}
static int path_valid(const char *p){
 size_t n=path_len(p,NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX),i,component=1u;
 if(n<2u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX||p[0]!='/'||p[n-1u]=='/')return 0;
 for(i=1u;i<n;i++){
  unsigned char ch=(unsigned char)p[i];
  if(ch<0x20u||ch==0x7fu||p[i]=='\\')return 0;
  if(p[i]=='/'){
   size_t length=i-component;
   if(length==0u)return 0;
   if((length==1u&&p[component]=='.')||
      (length==2u&&p[component]=='.'&&p[component+1u]=='.'))return 0;
   component=i+1u;
  }
 }
 {
  size_t length=n-component;
  if(length==0u||(length==1u&&p[component]=='.')||
     (length==2u&&p[component]=='.'&&p[component+1u]=='.'))return 0;
 }
 return 1;
}
static const nusantara_arm64_fm_entry_t *find_meta(const nusantara_arm64_fm_store_t *m,const char *p){
 size_t i;for(i=0;i<m->count;i++)if(strcmp(m->entries[i].path,p)==0)return &m->entries[i];return NULL;
}
static int parent_exists(const nusantara_arm64_fm_store_t *m,const char *p){
 char parent[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];size_t n=path_len(p,sizeof(parent)),i;
 if(n>=sizeof(parent))return 0;
 memcpy(parent,p,n+1u);
 for(i=n;i>0u;i--)if(parent[i-1u]=='/'){
  if(i==1u)return m->count>0u&&m->entries[0].kind==NUSANTARA_ARM64_FM_DIRECTORY&&strcmp(m->entries[0].path,"/")==0;
  parent[i-1u]='\0';
  {const nusantara_arm64_fm_entry_t *e=find_meta(m,parent);return e&&e->kind==NUSANTARA_ARM64_FM_DIRECTORY;}
 }
 return 0;
}
nusantara_arm64_fm_boot_status_t nusantara_arm64_fm_boot_validate_v1(
 const nusantara_arm64_fm_superblock_t *s,const nusantara_arm64_fm_store_t *m,
 const nusantara_arm64_fm_file_extent_map_t *map,const uint8_t *bitmap,size_t bytes){
 uint64_t required_blocks,blocks=0,extent_blocks_total=0,allocated_data_blocks=0,i,j,k,a,b,total_bytes;size_t expected;
 const nusantara_arm64_fm_entry_t *meta;
 if(!s||!m||!map||!bitmap||s->block_size<NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1||
    s->total_blocks==0u||s->reserved_blocks==0u||s->reserved_blocks>s->total_blocks||
    s->bitmap_start<s->reserved_blocks||s->bitmap_start>s->total_blocks||
    s->bitmap_blocks==0u||s->bitmap_blocks>s->total_blocks-s->bitmap_start||
    s->total_blocks>UINT64_MAX/s->block_size)return NUSANTARA_ARM64_FM_BOOT_INVALID_ARGUMENT;
 if(s->total_blocks/8u+(s->total_blocks%8u!=0u)>(uint64_t)SIZE_MAX)
  return NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR;
 expected=(size_t)(s->total_blocks/8u+(s->total_blocks%8u!=0u));
 if(bytes!=expected||m->count==0u||m->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||
    map->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR;
 /* Bit di luar kapasitas volume harus nol; bit liar di padding dapat
    menyamarkan kerusakan atau salah hitung ukuran bitmap saat pemulihan. */
 if((s->total_blocks%8u)!=0u){
  uint8_t valid_mask=(uint8_t)((1u<<(s->total_blocks%8u))-1u);
  if((bitmap[expected-1u]&(uint8_t)~valid_mask)!=0u)
   return NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR;
 }
 if(strcmp(m->entries[0].path,"/")!=0||m->entries[0].kind!=NUSANTARA_ARM64_FM_DIRECTORY)
  return NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR;
 for(i=0;i<m->count;i++){
  const nusantara_arm64_fm_entry_t *e=&m->entries[i];
  if((i==0u?strcmp(e->path,"/")!=0:!path_valid(e->path))||
     (e->kind!=NUSANTARA_ARM64_FM_DIRECTORY&&e->kind!=NUSANTARA_ARM64_FM_FILE))
   return NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR;
  for(j=0;j<i;j++)if(strcmp(e->path,m->entries[j].path)==0)return NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR;
  if(i>0u&&!parent_exists(m,e->path))return NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR;
  if(e->kind==NUSANTARA_ARM64_FM_DIRECTORY&&e->size_bytes!=0u)return NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR;
 }
 for(i=0;i<s->reserved_blocks;i++)if(!bit_get(bitmap,i))return NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR;
 for(i=s->bitmap_start;i<s->bitmap_start+s->bitmap_blocks;i++)if(!bit_get(bitmap,i))return NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR;
 for(i=0;i<map->count;i++){
  const nusantara_arm64_fm_file_extent_entry_t *x=&map->entries[i];
  size_t n=path_len(x->path,sizeof(x->path));
  if(n==0u||n>=sizeof(x->path)||!path_valid(x->path)||
     x->extent_count>NUSANTARA_ARM64_FM_EXTENT_MAX)
   return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
  meta=find_meta(m,x->path);
  if(!meta||meta->kind!=NUSANTARA_ARM64_FM_FILE)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
  for(j=0;j<i;j++)if(strcmp(map->entries[j].path,x->path)==0)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
  blocks=0u;
  for(j=0;j<x->extent_count;j++){
   a=x->extents[j].first_block;b=x->extents[j].block_count;
   if(b==0u||a>=s->total_blocks||b>s->total_blocks-a||a<s->reserved_blocks||
      (a<s->bitmap_start+s->bitmap_blocks&&s->bitmap_start<a+b))
    return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
   if(UINT64_MAX-blocks<b)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
   blocks+=b;
   for(k=0;k<b;k++)if(!bit_get(bitmap,a+k))return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
   for(k=0;k<i;k++){
    size_t z;for(z=0;z<map->entries[k].extent_count;z++){
     uint64_t c=map->entries[k].extents[z].first_block,d=map->entries[k].extents[z].block_count;
     if(a<c+d&&c<a+b)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
    }
   }
   for(k=0;k<j;k++){
    uint64_t c=x->extents[k].first_block,d=x->extents[k].block_count;
    if(a<c+d&&c<a+b)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
   }
  }
  required_blocks=meta->size_bytes/s->block_size+(meta->size_bytes%s->block_size!=0u);
  if(blocks!=required_blocks)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
  if(UINT64_MAX-extent_blocks_total<blocks)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
  extent_blocks_total+=blocks;
 }
 /* Audit dua arah: semua blok extent sudah terbukti teralokasi dan tidak
    saling tumpang tindih. Jumlah bit teralokasi di area data harus sama
    dengan jumlah blok extent agar kebocoran/orphan allocation terdeteksi. */
 for(i=s->reserved_blocks;i<s->total_blocks;i++){
  if(i>=s->bitmap_start&&i<s->bitmap_start+s->bitmap_blocks)continue;
  if(bit_get(bitmap,i)){
   if(allocated_data_blocks==UINT64_MAX)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
   allocated_data_blocks++;
  }
 }
 if(allocated_data_blocks!=extent_blocks_total)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
 for(i=0;i<m->count;i++)if(m->entries[i].kind==NUSANTARA_ARM64_FM_FILE&&m->entries[i].size_bytes>0u){
  int found=0;for(j=0;j<map->count;j++)if(strcmp(m->entries[i].path,map->entries[j].path)==0)found=1;
  if(!found)return NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR;
 }
 total_bytes=s->total_blocks*s->block_size;
 if(total_bytes==0u)return NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR;
 return NUSANTARA_ARM64_FM_BOOT_OK;
}
nusantara_arm64_fm_boot_status_t nusantara_arm64_fm_boot_mount_v1(
 nusantara_arm64_fm_boot_state_t *state,nusantara_arm64_fm_storage_device_t *device,
 nusantara_arm64_fm_delete_journal_v1_t *journal,nusantara_arm64_fm_store_t *metadata,
 nusantara_arm64_fm_file_extent_map_t *extents,uint8_t *bitmap,size_t bitmap_bytes){
 nusantara_arm64_fm_superblock_status_t sb;
 nusantara_arm64_fm_delete_tx_status_t recovered;
 nusantara_arm64_fm_boot_status_t valid;
 if(!state||!device||!journal||!metadata||!extents||!bitmap)return NUSANTARA_ARM64_FM_BOOT_INVALID_ARGUMENT;
 memset(state,0,sizeof(*state));state->device=device;state->journal=journal;
 sb=nusantara_arm64_fm_superblock_mount_v1(device,&state->superblock);
 if(sb!=NUSANTARA_ARM64_FM_SB_OK)return NUSANTARA_ARM64_FM_BOOT_SUPERBLOCK_ERROR;
 if(journal->device!=device||journal->bitmap_bytes!=bitmap_bytes||
    bitmap_bytes!=(size_t)(state->superblock.total_blocks/8u+(state->superblock.total_blocks%8u!=0u)))
  return NUSANTARA_ARM64_FM_BOOT_INVALID_ARGUMENT;
 recovered=nusantara_arm64_fm_delete_journal_recover_v1(journal,metadata,extents,bitmap,bitmap_bytes);
 if(recovered!=NUSANTARA_ARM64_FM_DELETE_TX_OK)return NUSANTARA_ARM64_FM_BOOT_RECOVERY_ERROR;
 valid=nusantara_arm64_fm_boot_validate_v1(&state->superblock,metadata,extents,bitmap,bitmap_bytes);
 if(valid!=NUSANTARA_ARM64_FM_BOOT_OK)return valid;
 state->allocator.device=device;state->allocator.bitmap=bitmap;state->allocator.bitmap_bytes=bitmap_bytes;
 state->allocator.block_size=state->superblock.block_size;
 state->allocator.total_blocks=state->superblock.total_blocks;
 state->allocator.reserved_blocks=state->superblock.reserved_blocks;
 state->mounted=1;return NUSANTARA_ARM64_FM_BOOT_OK;
}
