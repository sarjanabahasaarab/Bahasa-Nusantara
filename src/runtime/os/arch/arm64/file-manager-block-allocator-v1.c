/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-block-allocator-v1.h"
#include <string.h>
static int bit_get(const uint8_t *map,uint64_t n) {
 return (map[(size_t)(n/8u)] & (uint8_t)(1u << (unsigned)(n%8u))) != 0u;
}
static void bit_set(uint8_t *map,uint64_t n) {
 map[(size_t)(n/8u)] |= (uint8_t)(1u << (unsigned)(n%8u));
}
static void bit_clear(uint8_t *map,uint64_t n) {
 map[(size_t)(n/8u)] &= (uint8_t)~(uint8_t)(1u << (unsigned)(n%8u));
}
static int valid(const nusantara_arm64_fm_block_allocator_t *a) {
 if(!a||!a->device||!a->bitmap||a->block_size==0u||a->total_blocks==0u||
    a->reserved_blocks>a->total_blocks)return 0;
 if(a->total_blocks/8u+(a->total_blocks%8u!=0u)>a->bitmap_bytes)return 0;
 if(a->total_blocks>a->device->capacity_bytes/a->block_size)return 0;
 return nusantara_arm64_fm_storage_validate_v1(a->device)==NUSANTARA_ARM64_FM_STORAGE_OK;
}
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_allocator_init_v1(
 nusantara_arm64_fm_block_allocator_t *a,nusantara_arm64_fm_storage_device_t *d,
 uint8_t *map,size_t map_bytes,uint64_t block_size,uint64_t total,uint64_t reserved) {
 uint64_t i; size_t needed;
 if(!a||!d||!map||block_size==0u||total==0u||reserved>total||
    total>d->capacity_bytes/block_size)return NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT;
 needed=(size_t)(total/8u+(total%8u!=0u));
 if(map_bytes<needed)return NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT;
 memset(map,0,needed);
 a->device=d;a->bitmap=map;a->bitmap_bytes=map_bytes;
 a->block_size=block_size;a->total_blocks=total;a->reserved_blocks=reserved;
 for(i=0u;i<reserved;++i)bit_set(map,i);
 return NUSANTARA_ARM64_FM_ALLOC_OK;
}
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_alloc_v1(
 nusantara_arm64_fm_block_allocator_t *a,uint64_t *out) {
 uint64_t i;
 if(!valid(a)||!out)return NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT;
 for(i=a->reserved_blocks;i<a->total_blocks;++i)if(!bit_get(a->bitmap,i)) {
  bit_set(a->bitmap,i);*out=i;return NUSANTARA_ARM64_FM_ALLOC_OK;
 }
 return NUSANTARA_ARM64_FM_ALLOC_NO_SPACE;
}
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_free_v1(
 nusantara_arm64_fm_block_allocator_t *a,uint64_t block) {
 if(!valid(a))return NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT;
 if(block>=a->total_blocks)return NUSANTARA_ARM64_FM_ALLOC_OUT_OF_RANGE;
 if(block<a->reserved_blocks)return NUSANTARA_ARM64_FM_ALLOC_RESERVED;
 if(!bit_get(a->bitmap,block))return NUSANTARA_ARM64_FM_ALLOC_ALREADY_FREE;
 bit_clear(a->bitmap,block);return NUSANTARA_ARM64_FM_ALLOC_OK;
}
static nusantara_arm64_fm_allocator_status_t block_io(
 nusantara_arm64_fm_block_allocator_t *a,uint64_t block,void *buffer,int write) {
 uint64_t offset;
 if(!valid(a)||!buffer)return NUSANTARA_ARM64_FM_ALLOC_INVALID_ARGUMENT;
 if(block>=a->total_blocks||!bit_get(a->bitmap,block))return NUSANTARA_ARM64_FM_ALLOC_OUT_OF_RANGE;
 offset=block*a->block_size;
 if((write?nusantara_arm64_fm_storage_write_v1(a->device,offset,buffer,(size_t)a->block_size):
           nusantara_arm64_fm_storage_read_v1(a->device,offset,buffer,(size_t)a->block_size))
    !=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_ALLOC_STORAGE_ERROR;
 return NUSANTARA_ARM64_FM_ALLOC_OK;
}
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_read_v1(
 nusantara_arm64_fm_block_allocator_t *a,uint64_t b,void *p) {return block_io(a,b,p,0);}
nusantara_arm64_fm_allocator_status_t nusantara_arm64_fm_block_write_v1(
 nusantara_arm64_fm_block_allocator_t *a,uint64_t b,const void *p) {
 return block_io(a,b,(void *)p,1);
}
