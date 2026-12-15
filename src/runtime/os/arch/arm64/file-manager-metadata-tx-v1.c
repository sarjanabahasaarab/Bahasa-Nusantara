/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-metadata-tx-v1.h"
#include <string.h>
#define ENTRY_FIXED 11u
#define MAX_BYTES (4u+NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX*(ENTRY_FIXED+NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX))
static void put32(uint8_t *p,uint32_t v){unsigned i;for(i=0;i<4u;i++)p[i]=(uint8_t)(v>>(8u*i));}
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put64(uint8_t *p,uint64_t v){unsigned i;for(i=0;i<8u;i++)p[i]=(uint8_t)(v>>(8u*i));}
static uint64_t get64(const uint8_t *p){uint64_t v=0;unsigned i;for(i=0;i<8u;i++)v|=(uint64_t)p[i]<<(8u*i);return v;}
static nusantara_arm64_fm_metadata_tx_status_t encode(nusantara_arm64_fm_metadata_tx_t *t,size_t *out){
 size_t i,at=4u; if(t->store->count==0u||t->store->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return NUSANTARA_ARM64_FM_META_TX_CORRUPT;
 put32(t->payload,(uint32_t)t->store->count);
 for(i=0;i<t->store->count;i++){
  const nusantara_arm64_fm_entry_t *e=&t->store->entries[i];size_t n=strlen(e->path);
  if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX||at+ENTRY_FIXED+n>t->payload_capacity)return NUSANTARA_ARM64_FM_META_TX_RANGE_ERROR;
  t->payload[at]=(uint8_t)e->kind;put64(t->payload+at+1u,e->size_bytes);t->payload[at+9u]=(uint8_t)n;t->payload[at+10u]=(uint8_t)(n>>8);memcpy(t->payload+at+ENTRY_FIXED,e->path,n);at+=ENTRY_FIXED+n;
 }
 *out=at;return NUSANTARA_ARM64_FM_META_TX_OK;
}
static nusantara_arm64_fm_metadata_tx_status_t persist(nusantara_arm64_fm_metadata_tx_t *t){
 size_t n;nusantara_arm64_fm_metadata_tx_status_t s=encode(t,&n);
 if(s!=NUSANTARA_ARM64_FM_META_TX_OK)return s;
 if(n+8u>t->payload_capacity||n+NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1>t->scratch_capacity)return NUSANTARA_ARM64_FM_META_TX_RANGE_ERROR;
 memmove(t->payload+8u,t->payload,n);put64(t->payload,t->metadata_offset);++t->sequence;
 if(nusantara_arm64_fm_journal_commit_v1(t->device,t->journal_offset,t->journal_capacity,t->sequence,t->payload,n+8u,t->scratch,t->scratch_capacity)!=NUSANTARA_ARM64_FM_JOURNAL_OK){--t->sequence;return NUSANTARA_ARM64_FM_META_TX_JOURNAL_ERROR;}
 return NUSANTARA_ARM64_FM_META_TX_OK;
}
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_init_v1(
 nusantara_arm64_fm_metadata_tx_t *t,nusantara_arm64_fm_store_t *store,nusantara_arm64_fm_storage_device_t *d,
 uint64_t mo,uint64_t jo,uint64_t jc,uint64_t seq,uint8_t *payload,size_t pc,uint8_t *scratch,size_t sc){
 if(!t||!store||!d||!payload||!scratch||!d->read||!d->write||!d->flush)return NUSANTARA_ARM64_FM_META_TX_INVALID_ARGUMENT;
 if(pc<MAX_BYTES+8u||sc<NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+MAX_BYTES||jc<NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+MAX_BYTES||
    mo>d->capacity_bytes||MAX_BYTES>d->capacity_bytes-mo||jo>d->capacity_bytes||jc>d->capacity_bytes-jo||
    (mo<jo+jc&&jo<mo+MAX_BYTES))return NUSANTARA_ARM64_FM_META_TX_RANGE_ERROR;
 t->store=store;t->device=d;t->metadata_offset=mo;t->journal_offset=jo;t->journal_capacity=jc;t->sequence=seq;t->payload=payload;t->payload_capacity=pc;t->scratch=scratch;t->scratch_capacity=sc;
 return NUSANTARA_ARM64_FM_META_TX_OK;
}
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_recover_v1(nusantara_arm64_fm_metadata_tx_t *t){
 uint8_t head[4];uint32_t count;size_t i,at=4u;uint8_t *buf;
 if(!t||!t->store)return NUSANTARA_ARM64_FM_META_TX_INVALID_ARGUMENT;
 {nusantara_arm64_fm_journal_status_t j=nusantara_arm64_fm_journal_recover_v1(t->device,t->journal_offset,t->journal_capacity,t->scratch,t->scratch_capacity);
  if(j!=NUSANTARA_ARM64_FM_JOURNAL_OK&&j!=NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING)return NUSANTARA_ARM64_FM_META_TX_JOURNAL_ERROR;}
 if(nusantara_arm64_fm_storage_read_v1(t->device,t->metadata_offset,head,sizeof(head))!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_META_TX_STORAGE_ERROR;
 count=get32(head);if(count==0u||count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return NUSANTARA_ARM64_FM_META_TX_CORRUPT;
 buf=t->payload;if(nusantara_arm64_fm_storage_read_v1(t->device,t->metadata_offset,buf,4u)!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_META_TX_STORAGE_ERROR;
 for(i=0;i<count;i++){
  uint8_t fixed[ENTRY_FIXED];uint16_t n;
  if(at+ENTRY_FIXED>t->payload_capacity)return NUSANTARA_ARM64_FM_META_TX_RANGE_ERROR;
  if(nusantara_arm64_fm_storage_read_v1(t->device,t->metadata_offset+at,fixed,sizeof(fixed))!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_META_TX_STORAGE_ERROR;
  n=(uint16_t)fixed[9]|((uint16_t)fixed[10]<<8);if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX||at+ENTRY_FIXED+n>t->payload_capacity)return NUSANTARA_ARM64_FM_META_TX_CORRUPT;
  buf[at]=fixed[0];memcpy(buf+at+1u,fixed+1u,8u);buf[at+9u]=fixed[9];buf[at+10u]=fixed[10];
  if(nusantara_arm64_fm_storage_read_v1(t->device,t->metadata_offset+at+ENTRY_FIXED,buf+at+ENTRY_FIXED,n)!=NUSANTARA_ARM64_FM_STORAGE_OK)return NUSANTARA_ARM64_FM_META_TX_STORAGE_ERROR;
  at+=ENTRY_FIXED+n;
 }
 memset(t->store,0,sizeof(*t->store));t->store->count=count;at=4u;
 for(i=0;i<count;i++){nusantara_arm64_fm_entry_t *e=&t->store->entries[i];uint16_t n=(uint16_t)buf[at+9u]|((uint16_t)buf[at+10u]<<8);
  e->kind=(nusantara_arm64_fm_kind_t)buf[at];e->size_bytes=get64(buf+at+1u);memcpy(e->path,buf+at+ENTRY_FIXED,n);e->path[n]='\0';at+=ENTRY_FIXED+n;
 }
 return NUSANTARA_ARM64_FM_META_TX_OK;
}
static nusantara_arm64_fm_metadata_tx_status_t apply(nusantara_arm64_fm_metadata_tx_t *t,nusantara_arm64_fm_status_t (*fn)(nusantara_arm64_fm_store_t *,const char *,const char *),const char *a,const char *b){
 nusantara_arm64_fm_store_t before;nusantara_arm64_fm_metadata_tx_status_t s;
 if(!t||!t->store||!fn)return NUSANTARA_ARM64_FM_META_TX_INVALID_ARGUMENT;
 before=*t->store;if(fn(t->store,a,b)!=NUSANTARA_ARM64_FM_OK){*t->store=before;return NUSANTARA_ARM64_FM_META_TX_OPERATION_ERROR;}
 s=persist(t);if(s!=NUSANTARA_ARM64_FM_META_TX_OK)*t->store=before;return s;
}
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_add_v1(nusantara_arm64_fm_metadata_tx_t *t,const char *p,nusantara_arm64_fm_kind_t k,uint64_t z){
 nusantara_arm64_fm_store_t before;nusantara_arm64_fm_metadata_tx_status_t s;
 if(!t||!t->store)return NUSANTARA_ARM64_FM_META_TX_INVALID_ARGUMENT;before=*t->store;
 if(nusantara_arm64_fm_add_entry_v1(t->store,p,k,z)!=NUSANTARA_ARM64_FM_OK){*t->store=before;return NUSANTARA_ARM64_FM_META_TX_OPERATION_ERROR;}
 s=persist(t);if(s!=NUSANTARA_ARM64_FM_META_TX_OK)*t->store=before;return s;
}
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_copy_v1(nusantara_arm64_fm_metadata_tx_t *t,const char *a,const char *b){return apply(t,nusantara_arm64_fm_copy_file_v1,a,b);}
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_move_v1(nusantara_arm64_fm_metadata_tx_t *t,const char *a,const char *b){return apply(t,nusantara_arm64_fm_move_file_v1,a,b);}
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_rename_v1(nusantara_arm64_fm_metadata_tx_t *t,const char *a,const char *b){return apply(t,nusantara_arm64_fm_rename_file_v1,a,b);}
nusantara_arm64_fm_metadata_tx_status_t nusantara_arm64_fm_metadata_tx_delete_v1(nusantara_arm64_fm_metadata_tx_t *t,const char *p){
 nusantara_arm64_fm_store_t before;nusantara_arm64_fm_metadata_tx_status_t s;
 if(!t||!t->store)return NUSANTARA_ARM64_FM_META_TX_INVALID_ARGUMENT;before=*t->store;
 if(nusantara_arm64_fm_delete_file_v1(t->store,p)!=NUSANTARA_ARM64_FM_OK){*t->store=before;return NUSANTARA_ARM64_FM_META_TX_OPERATION_ERROR;}
 s=persist(t);if(s!=NUSANTARA_ARM64_FM_META_TX_OK)*t->store=before;return s;
}