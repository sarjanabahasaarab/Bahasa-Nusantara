/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-delete-journal-v1.h"
#include <string.h>
#define JMAGIC "NFMX"
#define JHEAD 20u
static size_t bounded_len(const char*s,size_t cap){size_t n=0;while(n<cap&&s[n])n++;return n;}
static void p16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void p32(uint8_t*p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8u*i));}
static void p64(uint8_t*p,uint64_t v){unsigned i;for(i=0;i<8;i++)p[i]=(uint8_t)(v>>(8u*i));}
static uint16_t g16(const uint8_t*p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}
static uint32_t g32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t g64(const uint8_t*p){uint64_t v=0;unsigned i;for(i=0;i<8;i++)v|=(uint64_t)p[i]<<(8u*i);return v;}
static int put(uint8_t*b,size_t cap,size_t*at,const void*p,size_t n){if(*at>cap||n>cap-*at)return 0;memcpy(b+*at,p,n);*at+=n;return 1;}
static int get(const uint8_t*b,size_t cap,size_t*at,void*p,size_t n){if(*at>cap||n>cap-*at)return 0;memcpy(p,b+*at,n);*at+=n;return 1;}
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_journal_init_v1(
 nusantara_arm64_fm_delete_journal_v1_t*t,nusantara_arm64_fm_storage_device_t*d,
 uint64_t jo,uint64_t jc,uint64_t so,uint64_t seq,uint8_t*p,size_t pc,
 uint8_t*s,size_t sc,size_t bb){
 size_t minimum=JHEAD+8u+NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX*(NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX+11u)
 +NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX*(NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX+2u+NUSANTARA_ARM64_FM_EXTENT_MAX*16u)+bb;
 if(!t||!d||!p||!s||!d->read||!d->write||!d->flush||bb==0u||pc<minimum||
    sc<NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+minimum-8u||
    jo>d->capacity_bytes||jc>d->capacity_bytes-jo||
    so>d->capacity_bytes||minimum-JHEAD-8u>d->capacity_bytes-so||
    (so<jo+jc&&jo<so+(minimum-JHEAD-8u)))return NUSANTARA_ARM64_FM_DELETE_TX_INVALID_ARGUMENT;
 t->device=d;t->journal_offset=jo;t->journal_capacity=jc;t->state_offset=so;t->sequence=seq;
 t->payload=p;t->payload_capacity=pc;t->journal_scratch=s;t->journal_scratch_capacity=sc;t->bitmap_bytes=bb;
 return NUSANTARA_ARM64_FM_DELETE_TX_OK;
}
int nusantara_arm64_fm_delete_journal_commit_v1(void*ctx,const nusantara_arm64_fm_store_t*m,
 const nusantara_arm64_fm_file_extent_map_t*e,const uint8_t*bitmap,size_t bn){
 nusantara_arm64_fm_delete_journal_v1_t*t=ctx;size_t at=JHEAD,i,j,n;uint8_t tmp[8];
 if(!t||!m||!e||!bitmap||bn!=t->bitmap_bytes||m->count==0u||
    m->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||e->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return -1;
 memset(t->payload,0,t->payload_capacity);memcpy(t->payload,JMAGIC,4);p32(t->payload+4,1u);
 p32(t->payload+8,(uint32_t)m->count);p32(t->payload+12,(uint32_t)e->count);p32(t->payload+16,(uint32_t)bn);
 for(i=0;i<m->count;i++){
  n=bounded_len(m->entries[i].path,NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX);
  if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX)return -1;
  t->payload[at++]=(uint8_t)m->entries[i].kind;p64(tmp,m->entries[i].size_bytes);
  if(!put(t->payload,t->payload_capacity,&at,tmp,8u))return -1;
  p16(tmp,(uint16_t)n);if(!put(t->payload,t->payload_capacity,&at,tmp,2u)||
    !put(t->payload,t->payload_capacity,&at,m->entries[i].path,n))return -1;
 }
 for(i=0;i<e->count;i++){
  n=bounded_len(e->entries[i].path,NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX);
  if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX||
     e->entries[i].extent_count>NUSANTARA_ARM64_FM_EXTENT_MAX)return -1;
  p16(tmp,(uint16_t)n);if(!put(t->payload,t->payload_capacity,&at,tmp,2u)||
    !put(t->payload,t->payload_capacity,&at,e->entries[i].path,n))return -1;
  p16(tmp,(uint16_t)e->entries[i].extent_count);
  if(!put(t->payload,t->payload_capacity,&at,tmp,2u))return -1;
  for(j=0;j<e->entries[i].extent_count;j++){
   p64(tmp,e->entries[i].extents[j].first_block);
   if(!put(t->payload,t->payload_capacity,&at,tmp,8u))return -1;
   p64(tmp,e->entries[i].extents[j].block_count);
   if(!put(t->payload,t->payload_capacity,&at,tmp,8u))return -1;
  }
 }
 if(!put(t->payload,t->payload_capacity,&at,bitmap,bn)||at>t->payload_capacity-8u)return -1;
 memmove(t->payload+8u,t->payload,at);p64(t->payload,t->state_offset);
 if(nusantara_arm64_fm_journal_commit_v1(t->device,t->journal_offset,t->journal_capacity,
   ++t->sequence,t->payload,at+8u,t->journal_scratch,t->journal_scratch_capacity)!=NUSANTARA_ARM64_FM_JOURNAL_OK){--t->sequence;return -1;}
 return 0;
}
nusantara_arm64_fm_delete_tx_status_t nusantara_arm64_fm_delete_journal_recover_v1(
 nusantara_arm64_fm_delete_journal_v1_t*t,nusantara_arm64_fm_store_t*m,
 nusantara_arm64_fm_file_extent_map_t*e,uint8_t*bitmap,size_t bn){
 size_t at=JHEAD,i,j,n;nusantara_arm64_fm_journal_status_t js;uint32_t mc,ec,bb;uint8_t tmp[8];
 if(!t||!m||!e||!bitmap||bn!=t->bitmap_bytes)return NUSANTARA_ARM64_FM_DELETE_TX_INVALID_ARGUMENT;
 js=nusantara_arm64_fm_journal_recover_v1(t->device,t->journal_offset,t->journal_capacity,
   t->journal_scratch,t->journal_scratch_capacity);
 if(js!=NUSANTARA_ARM64_FM_JOURNAL_OK&&js!=NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING)
  return NUSANTARA_ARM64_FM_DELETE_TX_COMMIT_FAILED;
 if(nusantara_arm64_fm_storage_read_v1(t->device,t->state_offset,t->payload,JHEAD)!=NUSANTARA_ARM64_FM_STORAGE_OK||
   memcmp(t->payload,JMAGIC,4)!=0||g32(t->payload+4)!=1u)
  return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
 mc=g32(t->payload+8);ec=g32(t->payload+12);bb=g32(t->payload+16);
 if(mc==0u||mc>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||ec>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||bb!=bn)
  return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
 if(nusantara_arm64_fm_storage_read_v1(t->device,t->state_offset+JHEAD,t->payload+JHEAD,t->payload_capacity-JHEAD)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_DELETE_TX_COMMIT_FAILED;
 memset(m,0,sizeof(*m));memset(e,0,sizeof(*e));m->count=mc;e->count=ec;
 for(i=0;i<mc;i++){
  if(at+11u>t->payload_capacity)return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  m->entries[i].kind=(nusantara_arm64_fm_kind_t)t->payload[at++];
  m->entries[i].size_bytes=g64(t->payload+at);at+=8u;n=g16(t->payload+at);at+=2u;
  if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX||!get(t->payload,t->payload_capacity,&at,m->entries[i].path,n))
   return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  m->entries[i].path[n]='\0';
 }
 for(i=0;i<ec;i++){
  if(at+2u>t->payload_capacity)return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  n=g16(t->payload+at);at+=2u;
  if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX||!get(t->payload,t->payload_capacity,&at,e->entries[i].path,n))
   return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  e->entries[i].path[n]='\0';if(at+2u>t->payload_capacity)return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  e->entries[i].extent_count=g16(t->payload+at);at+=2u;
  if(e->entries[i].extent_count>NUSANTARA_ARM64_FM_EXTENT_MAX)return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
  for(j=0;j<e->entries[i].extent_count;j++){
   if(!get(t->payload,t->payload_capacity,&at,tmp,8u))return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
   e->entries[i].extents[j].first_block=g64(tmp);
   if(!get(t->payload,t->payload_capacity,&at,tmp,8u))return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
   e->entries[i].extents[j].block_count=g64(tmp);
  }
 }
 if(!get(t->payload,t->payload_capacity,&at,bitmap,bn))return NUSANTARA_ARM64_FM_DELETE_TX_CORRUPT_MAP;
 return NUSANTARA_ARM64_FM_DELETE_TX_OK;
}
