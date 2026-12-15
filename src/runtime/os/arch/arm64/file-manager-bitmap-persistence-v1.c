/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-bitmap-persistence-v1.h"
#include <string.h>
static int bit_is_set(const uint8_t *p,uint64_t n){return (p[(size_t)(n/8u)]&(uint8_t)(1u<<(unsigned)(n%8u)))!=0u;}
static void bit_set(uint8_t *p,uint64_t n){p[(size_t)(n/8u)]|=(uint8_t)(1u<<(unsigned)(n%8u));}
static nusantara_arm64_fm_bitmap_status_t validate(
 const nusantara_arm64_fm_storage_device_t *d,const nusantara_arm64_fm_superblock_t *s,
 const uint8_t *map,size_t map_bytes,const uint8_t *scratch,size_t scratch_bytes){
 uint64_t required;
 if(!d||!s||!map||!scratch)return NUSANTARA_ARM64_FM_BITMAP_INVALID_ARGUMENT;
 if(nusantara_arm64_fm_superblock_validate_v1(d,s)!=NUSANTARA_ARM64_FM_SB_OK)
  return NUSANTARA_ARM64_FM_BITMAP_LAYOUT_ERROR;
 required=s->total_blocks/8u+(s->total_blocks%8u!=0u);
 if(required>map_bytes||s->block_size>scratch_bytes)
  return NUSANTARA_ARM64_FM_BITMAP_INVALID_ARGUMENT;
 return NUSANTARA_ARM64_FM_BITMAP_OK;
}
static void reserve_metadata(const nusantara_arm64_fm_superblock_t *s,uint8_t *map){
 uint64_t i,end=s->bitmap_start+s->bitmap_blocks;
 for(i=0u;i<s->reserved_blocks;++i)bit_set(map,i);
 for(i=s->bitmap_start;i<end;++i)bit_set(map,i);
}
nusantara_arm64_fm_bitmap_status_t nusantara_arm64_fm_bitmap_save_v1(
 nusantara_arm64_fm_storage_device_t *d,const nusantara_arm64_fm_superblock_t *s,
 uint8_t *map,size_t map_bytes,uint8_t *scratch,size_t scratch_bytes){
 nusantara_arm64_fm_bitmap_status_t st;uint64_t i,offset,base;
 size_t needed,copy;
 st=validate(d,s,map,map_bytes,scratch,scratch_bytes);if(st!=NUSANTARA_ARM64_FM_BITMAP_OK)return st;
 reserve_metadata(s,map);needed=(size_t)(s->total_blocks/8u+(s->total_blocks%8u!=0u));
 base=s->bitmap_start*s->block_size;
 for(i=0u;i<s->bitmap_blocks;++i){
  memset(scratch,0,(size_t)s->block_size);
  offset=i*s->block_size;copy=needed>(size_t)offset?needed-(size_t)offset:0u;
  if(copy>(size_t)s->block_size)copy=(size_t)s->block_size;
  if(copy!=0u)memcpy(scratch,map+(size_t)offset,copy);
  if(nusantara_arm64_fm_storage_write_v1(d,base+offset,scratch,(size_t)s->block_size)!=NUSANTARA_ARM64_FM_STORAGE_OK)
   return NUSANTARA_ARM64_FM_BITMAP_STORAGE_ERROR;
 }
 if(nusantara_arm64_fm_storage_flush_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_BITMAP_STORAGE_ERROR;
 return NUSANTARA_ARM64_FM_BITMAP_OK;
}
nusantara_arm64_fm_bitmap_status_t nusantara_arm64_fm_bitmap_load_v1(
 const nusantara_arm64_fm_storage_device_t *d,const nusantara_arm64_fm_superblock_t *s,
 uint8_t *map,size_t map_bytes,uint8_t *scratch,size_t scratch_bytes){
 nusantara_arm64_fm_bitmap_status_t st;uint64_t i,offset,base;
 size_t needed,copy;
 st=validate(d,s,map,map_bytes,scratch,scratch_bytes);if(st!=NUSANTARA_ARM64_FM_BITMAP_OK)return st;
 needed=(size_t)(s->total_blocks/8u+(s->total_blocks%8u!=0u));
 memset(map,0,needed);base=s->bitmap_start*s->block_size;
 for(i=0u;i<s->bitmap_blocks;++i){
  offset=i*s->block_size;
  if(nusantara_arm64_fm_storage_read_v1(d,base+offset,scratch,(size_t)s->block_size)!=NUSANTARA_ARM64_FM_STORAGE_OK)
   return NUSANTARA_ARM64_FM_BITMAP_STORAGE_ERROR;
  copy=needed>(size_t)offset?needed-(size_t)offset:0u;
  if(copy>(size_t)s->block_size)copy=(size_t)s->block_size;
  if(copy!=0u)memcpy(map+(size_t)offset,scratch,copy);
 }
 /* The format reserves both the initial system area and the bitmap's own blocks. */
 for(i=0u;i<s->reserved_blocks;++i)if(!bit_is_set(map,i))return NUSANTARA_ARM64_FM_BITMAP_CORRUPT;
 for(i=s->bitmap_start;i<s->bitmap_start+s->bitmap_blocks;++i)
  if(!bit_is_set(map,i))return NUSANTARA_ARM64_FM_BITMAP_CORRUPT;
 return NUSANTARA_ARM64_FM_BITMAP_OK;
}
