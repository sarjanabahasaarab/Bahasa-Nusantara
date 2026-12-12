/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-allocator-transaction-v1.h"
#include <string.h>
static nusantara_arm64_fm_allocator_tx_status_t map_alloc(nusantara_arm64_fm_allocator_status_t s){
 switch(s){
 case NUSANTARA_ARM64_FM_ALLOC_OK:return NUSANTARA_ARM64_FM_ALLOC_TX_OK;
 case NUSANTARA_ARM64_FM_ALLOC_NO_SPACE:return NUSANTARA_ARM64_FM_ALLOC_TX_NO_SPACE;
 case NUSANTARA_ARM64_FM_ALLOC_RESERVED:return NUSANTARA_ARM64_FM_ALLOC_TX_RESERVED;
 case NUSANTARA_ARM64_FM_ALLOC_ALREADY_FREE:return NUSANTARA_ARM64_FM_ALLOC_TX_ALREADY_FREE;
 case NUSANTARA_ARM64_FM_ALLOC_OUT_OF_RANGE:return NUSANTARA_ARM64_FM_ALLOC_TX_OUT_OF_RANGE;
 case NUSANTARA_ARM64_FM_ALLOC_STORAGE_ERROR:return NUSANTARA_ARM64_FM_ALLOC_TX_STORAGE_ERROR;
 default:return NUSANTARA_ARM64_FM_ALLOC_TX_INVALID_ARGUMENT;
 }
}
static size_t bitmap_size(const nusantara_arm64_fm_block_allocator_t *a){
 return (size_t)(a->total_blocks/8u+(a->total_blocks%8u!=0u));
}
static nusantara_arm64_fm_allocator_tx_status_t persist(nusantara_arm64_fm_allocator_transaction_t *t){
 size_t n=bitmap_size(t->allocator);uint64_t off=t->bitmap_storage_offset;unsigned i;
 if(n+8u>t->payload_capacity||n+NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1>t->journal_capacity||
    n+NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1>t->journal_scratch_capacity)
  return NUSANTARA_ARM64_FM_ALLOC_TX_RANGE_ERROR;
 for(i=0u;i<8u;++i)t->payload[i]=(uint8_t)(off>>(8u*i));
 memcpy(t->payload+8u,t->allocator->bitmap,n);++t->sequence;
 if(nusantara_arm64_fm_journal_commit_v1(t->allocator->device,t->journal_offset,
    t->journal_capacity,t->sequence,t->payload,n+8u,t->journal_scratch,
    t->journal_scratch_capacity)!=NUSANTARA_ARM64_FM_JOURNAL_OK){
  --t->sequence;return NUSANTARA_ARM64_FM_ALLOC_TX_JOURNAL_ERROR;
 }
 return NUSANTARA_ARM64_FM_ALLOC_TX_OK;
}
nusantara_arm64_fm_allocator_tx_status_t nusantara_arm64_fm_allocator_tx_init_v1(
 nusantara_arm64_fm_allocator_transaction_t *t,nusantara_arm64_fm_block_allocator_t *a,
 uint64_t bitmap_off,uint64_t journal_off,uint64_t journal_cap,uint64_t sequence,
 uint8_t *payload,size_t payload_cap,uint8_t *journal_scratch,size_t journal_scratch_cap,
 uint8_t *snapshot,size_t snapshot_cap){
 size_t n;
 if(!t||!a||!a->device||!a->bitmap||!payload||!journal_scratch||!snapshot)
  return NUSANTARA_ARM64_FM_ALLOC_TX_INVALID_ARGUMENT;
 n=bitmap_size(a);
 if(snapshot_cap<n||payload_cap<n+8u||journal_cap<NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+n||
    journal_scratch_cap<NUSANTARA_ARM64_FM_JOURNAL_HEADER_BYTES_V1+n||
    bitmap_off>a->device->capacity_bytes||n>a->device->capacity_bytes-bitmap_off||
    journal_off>a->device->capacity_bytes||journal_cap>a->device->capacity_bytes-journal_off||
    (bitmap_off<journal_off+journal_cap&&journal_off<bitmap_off+n))
  return NUSANTARA_ARM64_FM_ALLOC_TX_RANGE_ERROR;
 t->allocator=a;t->bitmap_storage_offset=bitmap_off;t->journal_offset=journal_off;
 t->journal_capacity=journal_cap;t->sequence=sequence;t->payload=payload;
 t->payload_capacity=payload_cap;t->journal_scratch=journal_scratch;
 t->journal_scratch_capacity=journal_scratch_cap;t->snapshot=snapshot;t->snapshot_capacity=snapshot_cap;
 return NUSANTARA_ARM64_FM_ALLOC_TX_OK;
}
nusantara_arm64_fm_allocator_tx_status_t nusantara_arm64_fm_allocator_tx_recover_v1(nusantara_arm64_fm_allocator_transaction_t *t){
 nusantara_arm64_fm_journal_status_t j;size_t n;
 if(!t||!t->allocator)return NUSANTARA_ARM64_FM_ALLOC_TX_INVALID_ARGUMENT;
 j=nusantara_arm64_fm_journal_recover_v1(t->allocator->device,t->journal_offset,t->journal_capacity,
    t->journal_scratch,t->journal_scratch_capacity);
 if(j!=NUSANTARA_ARM64_FM_JOURNAL_OK&&j!=NUSANTARA_ARM64_FM_JOURNAL_NO_PENDING)
  return NUSANTARA_ARM64_FM_ALLOC_TX_JOURNAL_ERROR;
 n=bitmap_size(t->allocator);if(n>t->snapshot_capacity)return NUSANTARA_ARM64_FM_ALLOC_TX_RANGE_ERROR;
 if(nusantara_arm64_fm_storage_read_v1(t->allocator->device,t->bitmap_storage_offset,t->allocator->bitmap,n)!=NUSANTARA_ARM64_FM_STORAGE_OK)
  return NUSANTARA_ARM64_FM_ALLOC_TX_STORAGE_ERROR;
 return NUSANTARA_ARM64_FM_ALLOC_TX_OK;
}
nusantara_arm64_fm_allocator_tx_status_t nusantara_arm64_fm_block_alloc_tx_v1(nusantara_arm64_fm_allocator_transaction_t *t,uint64_t *out){
 size_t n;nusantara_arm64_fm_allocator_status_t s;nusantara_arm64_fm_allocator_tx_status_t p;
 if(!t||!t->allocator||!out)return NUSANTARA_ARM64_FM_ALLOC_TX_INVALID_ARGUMENT;
 n=bitmap_size(t->allocator);if(n>t->snapshot_capacity)return NUSANTARA_ARM64_FM_ALLOC_TX_RANGE_ERROR;
 memcpy(t->snapshot,t->allocator->bitmap,n);s=nusantara_arm64_fm_block_alloc_v1(t->allocator,out);
 if(s!=NUSANTARA_ARM64_FM_ALLOC_OK)return map_alloc(s);
 p=persist(t);if(p!=NUSANTARA_ARM64_FM_ALLOC_TX_OK){memcpy(t->allocator->bitmap,t->snapshot,n);return p;}
 return NUSANTARA_ARM64_FM_ALLOC_TX_OK;
}
nusantara_arm64_fm_allocator_tx_status_t nusantara_arm64_fm_block_free_tx_v1(nusantara_arm64_fm_allocator_transaction_t *t,uint64_t block){
 size_t n;nusantara_arm64_fm_allocator_status_t s;nusantara_arm64_fm_allocator_tx_status_t p;
 if(!t||!t->allocator)return NUSANTARA_ARM64_FM_ALLOC_TX_INVALID_ARGUMENT;
 n=bitmap_size(t->allocator);if(n>t->snapshot_capacity)return NUSANTARA_ARM64_FM_ALLOC_TX_RANGE_ERROR;
 memcpy(t->snapshot,t->allocator->bitmap,n);s=nusantara_arm64_fm_block_free_v1(t->allocator,block);
 if(s!=NUSANTARA_ARM64_FM_ALLOC_OK)return map_alloc(s);
 p=persist(t);if(p!=NUSANTARA_ARM64_FM_ALLOC_TX_OK){memcpy(t->allocator->bitmap,t->snapshot,n);return p;}
 return NUSANTARA_ARM64_FM_ALLOC_TX_OK;
}
