/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-journal-v1.h"
#include <string.h>
static const uint8_t magic[8]={'N','U','S','J','N','L','0','1'};
static void put32(uint8_t *p,uint32_t v){unsigned i;for(i=0;i<4u;++i)p[i]=(uint8_t)(v>>(8u*i));}
static void put64(uint8_t *p,uint64_t v){unsigned i;for(i=0;i<8u;++i)p[i]=(uint8_t)(v>>(8u*i));}
static uint32_t get32(const uint8_t *p){uint32_t v=0;unsigned i;for(i=0;i<4u;++i)v|=(uint32_t)p[i]<<(8u*i);return v;}
static uint64_t get64(const uint8_t *p){uint64_t v=0;unsigned i;for(i=0;i<8u;++i)v|=(uint64_t)p[i]<<(8u*i);return v;}
static uint32_t crc32(const uint8_t *p,size_t n){uint32_t c=0xffffffffu;size_t i;unsigned b;for(i=0;i<n;++i){c^=p[i];for(b=0;b<8u;++b)c=(c&1u)?(c>>1)^0xedb88320u:c>>1;}return c^0xffffffffu;}
static int range_ok(uint64_t cap,uint64_t off,uint64_t len){return off<=cap&&len<=cap-off;}
static nusantara_arm64_fm_journal_status_t validate(
 const nusantara_arm64_fm_storage_device_t *d,uint64_t jo,uint64_t jc,
 uint8_t *scratch,size_t sc){
 if(!d||!scratch||nusantara_arm64_fm_storage_validate_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_JOURNAL_INVALID_ARGUMENT;
 if(jc<NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1||sc<NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1||
    !range_ok(d->capacity_bytes,jo,jc))return NUSANTARA_ARM64_FM_JOURNAL_RANGE_ERROR;
 return NUSANTARA_ARM64_FM_JOURNAL_OK;
}
static nusantara_arm64_fm_journal_status_t clear_record(nusantara_arm64_fm_storage_device_t *d,uint64_t jo){
 uint8_t zero[NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1]={0};
 if(nusantara_arm64_fm_storage_write_v1(d,jo,zero,sizeof(zero))!=NUSANTARA_ARM64_FM_STORAGE_OK||
    nusantara_arm64_fm_storage_flush_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR;
 return NUSANTARA_ARM64_FM_JOURNAL_OK;
}
nusantara_arm64_fm_journal_status_t nusantara_arm64_fm_journal_commit_v1(
 nusantara_arm64_fm_storage_device_t *d,uint64_t jo,uint64_t jc,uint64_t seq,
 const void *payload,size_t len,uint8_t *scratch,size_t sc){
 nusantara_arm64_fm_journal_status_t st;uint64_t target;uint32_t crc;
 if(!payload||len==0u||len>UINT32_MAX)return NUSANTARA_ARM64_FM_JOURNAL_INVALID_ARGUMENT;
 st=validate(d,jo,jc,scratch,sc);if(st!=NUSANTARA_ARM64_FM_JOURNAL_OK)return st;
 if(len>jc-NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1||
    len>sc-NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1)return NUSANTARA_ARM64_FM_JOURNAL_RANGE_ERROR;
 /* Payload layout: first eight bytes are the target byte offset. */
 if(len<9u)return NUSANTARA_ARM64_FM_JOURNAL_INVALID_ARGUMENT;
 target=get64((const uint8_t *)payload);
 if(!range_ok(d->capacity_bytes,target,(uint64_t)(len-8u)))return NUSANTARA_ARM64_FM_JOURNAL_RANGE_ERROR;
 memset(scratch,0,NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1);
 memcpy(scratch,magic,sizeof(magic));put32(scratch+8,1u);put32(scratch+12,1u);
 put64(scratch+16,seq);put64(scratch+24,target);put32(scratch+32,(uint32_t)(len-8u));
 memcpy(scratch+NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1,(const uint8_t *)payload+8u,len-8u);
 crc=crc32(scratch,NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+len-8u);put32(scratch+36,crc);
 if(nusantara_arm64_fm_storage_write_v1(d,jo,scratch,NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+len-8u)!=NUSANTARA_ARM64_FM_STORAGE_OK||
    nusantara_arm64_fm_storage_flush_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR;
 if(nusantara_arm64_fm_storage_write_v1(d,target,scratch+NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1,len-8u)!=NUSANTARA_ARM64_FM_STORAGE_OK||
    nusantara_arm64_fm_storage_flush_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR;
 return clear_record(d,jo);
}
nusantara_arm64_fm_journal_status_t nusantara_arm64_fm_journal_recover_v1(
 nusantara_arm64_fm_storage_device_t *d,uint64_t jo,uint64_t jc,uint8_t *scratch,size_t sc){
 nusantara_arm64_fm_journal_status_t st;uint32_t len,stored;uint64_t target;size_t total;
 st=validate(d,jo,jc,scratch,sc);if(st!=NUSANTARA_ARM64_FM_JOURNAL_OK)return st;
 if(nusantara_arm64_fm_storage_read_v1(d,jo,scratch,NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR;
 if(memcmp(scratch,magic,sizeof(magic))!=0){
  static const uint8_t zero[8]={0};
  return memcmp(scratch,zero,sizeof(zero))==0?NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING:NUSANTARA_ARM64_FM_JOURNAL_CORRUPT;
 }
 if(get32(scratch+8)!=1u||get32(scratch+12)!=1u)return NUSANTARA_ARM64_FM_JOURNAL_CORRUPT;
 len=get32(scratch+32);target=get64(scratch+24);stored=get32(scratch+36);
 if(len==0u||len>jc-NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1||
    !range_ok(d->capacity_bytes,target,len))return NUSANTARA_ARM64_FM_JOURNAL_CORRUPT;
 total=NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+(size_t)len;
 if(total>sc)return NUSANTARA_ARM64_FM_JOURNAL_RANGE_ERROR;
 if(nusantara_arm64_fm_storage_read_v1(d,jo,scratch,total)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR;
 put32(scratch+36,0u);
 if(crc32(scratch,total)!=stored)return NUSANTARA_ARM64_FM_JOURNAL_CORRUPT;
 if(nusantara_arm64_fm_storage_write_v1(d,target,scratch+NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1,len)!=NUSANTARA_ARM64_FM_STORAGE_OK||
    nusantara_arm64_fm_storage_flush_v1(d)!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_JOURNAL_STORAGE_ERROR;
 return clear_record(d,jo);
}
