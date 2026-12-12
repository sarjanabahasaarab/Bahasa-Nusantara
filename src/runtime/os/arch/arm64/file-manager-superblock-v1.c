/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-superblock-v1.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
static const uint8_t magic[8]={'N','U','S','A','N','T','R','A'};
static void put32(uint8_t *p,uint32_t v){unsigned i;for(i=0;i<4u;++i)p[i]=(uint8_t)(v>>(i*8u));}
static void put64(uint8_t *p,uint64_t v){unsigned i;for(i=0;i<8u;++i)p[i]=(uint8_t)(v>>(i*8u));}
static uint32_t get32(const uint8_t *p){uint32_t v=0;unsigned i;for(i=0;i<4u;++i)v|=(uint32_t)p[i]<<(i*8u);return v;}
static uint64_t get64(const uint8_t *p){uint64_t v=0;unsigned i;for(i=0;i<8u;++i)v|=(uint64_t)p[i]<<(i*8u);return v;}
static uint32_t crc32(const uint8_t *p,size_t n){
 uint32_t c=0xffffffffu;size_t i;unsigned b;
 for(i=0;i<n;++i){c^=p[i];for(b=0;b<8u;++b)c=(c&1u)?(c>>1)^0xedb88320u:c>>1;}
 return c^0xffffffffu;
}
nusantara_arm64_fm_superblock_status_t nusantara_arm64_fm_superblock_validate_v1(
 const nusantara_arm64_fm_storage_device_t *d,const nusantara_arm64_fm_superblock_t *s){
 uint64_t bitmap_bytes,needed;
 if(!d||!s||nusantara_arm64_fm_storage_validate_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_SB_INVALID_ARGUMENT;
 if(s->block_size<NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1||
    s->block_size>SIZE_MAX||s->total_blocks==0u||s->reserved_blocks==0u||
    s->reserved_blocks>s->total_blocks||s->total_blocks>d->capacity_bytes/s->block_size)
  return NUSANTARA_ARM64_FM_SB_LAYOUT_ERROR;
 bitmap_bytes=s->total_blocks/8u+(s->total_blocks%8u!=0u);
 needed=bitmap_bytes/s->block_size+(bitmap_bytes%s->block_size!=0u);
 if(s->bitmap_start<s->reserved_blocks||s->bitmap_blocks<needed||
    s->bitmap_start>s->total_blocks||s->bitmap_blocks>s->total_blocks-s->bitmap_start)
  return NUSANTARA_ARM64_FM_SB_LAYOUT_ERROR;
 return NUSANTARA_ARM64_FM_SB_OK;
}
static void encode(uint8_t out[NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1],const nusantara_arm64_fm_superblock_t *s){
 memset(out,0,NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1);
 memcpy(out,magic,sizeof(magic));put32(out+8,NUSANTARA_ARM64_FM_SUPERBLOCK_VERSION_V1);
 put32(out+12,NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1);put32(out+16,s->block_size);
 put32(out+20,0u);put64(out+24,s->total_blocks);put64(out+32,s->reserved_blocks);
 put64(out+40,s->bitmap_start);put64(out+48,s->bitmap_blocks);
 put32(out+56,0u);put32(out+60,(uint32_t)s->generation);
 put32(out+56,crc32(out,NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1));
}
nusantara_arm64_fm_superblock_status_t nusantara_arm64_fm_superblock_format_v1(
 nusantara_arm64_fm_storage_device_t *d,const nusantara_arm64_fm_superblock_t *s){
 uint8_t raw[NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1];
 if(nusantara_arm64_fm_superblock_validate_v1(d,s)!=NUSANTARA_ARM64_FM_SB_OK)
  return NUSANTARA_ARM64_FM_SB_LAYOUT_ERROR;
 encode(raw,s);
 if(nusantara_arm64_fm_storage_write_v1(d,0u,raw,sizeof(raw))!=NUSANTARA_ARM64_FM_STORAGE_OK||
    nusantara_arm64_fm_storage_flush_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_SB_STORAGE_ERROR;
 return NUSANTARA_ARM64_FM_SB_OK;
}
nusantara_arm64_fm_superblock_status_t nusantara_arm64_fm_superblock_mount_v1(
 const nusantara_arm64_fm_storage_device_t *d,nusantara_arm64_fm_superblock_t *out){
 uint8_t raw[NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1],saved[NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1];
 uint32_t version,stored_crc; nusantara_arm64_fm_superblock_t s;
 if(!d||!out||nusantara_arm64_fm_storage_validate_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_SB_INVALID_ARGUMENT;
 if(nusantara_arm64_fm_storage_read_v1(d,0u,raw,sizeof(raw))!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_SB_STORAGE_ERROR;
 if(memcmp(raw,magic,sizeof(magic))!=0||get32(raw+12)!=NUSANTARA_ARM64_FM_SUPERBLOCK_BYTES_V1)
  return NUSANTARA_ARM64_FM_SB_INVALID_FORMAT;
 version=get32(raw+8);if(version!=NUSANTARA_ARM64_FM_SUPERBLOCK_VERSION_V1)
  return NUSANTARA_ARM64_FM_SB_UNSUPPORTED_VERSION;
 stored_crc=get32(raw+56);memcpy(saved,raw,sizeof(raw));put32(saved+56,0u);
 if(crc32(saved,sizeof(saved))!=stored_crc)return NUSANTARA_ARM64_FM_SB_INVALID_FORMAT;
 s.block_size=get32(raw+16);s.total_blocks=get64(raw+24);s.reserved_blocks=get64(raw+32);
 s.bitmap_start=get64(raw+40);s.bitmap_blocks=get64(raw+48);s.generation=get32(raw+60);
 if(nusantara_arm64_fm_superblock_validate_v1(d,&s)!=NUSANTARA_ARM64_FM_SB_OK)
  return NUSANTARA_ARM64_FM_SB_LAYOUT_ERROR;
 *out=s;return NUSANTARA_ARM64_FM_SB_OK;
}
