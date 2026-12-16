/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-allocator-transaction-v1.h"
#include <assert.h>
#include <string.h>
typedef struct memdev{uint8_t bytes[4096];int fail_write,fail_flush;}memdev_t;
static int rd(void*c,uint64_t o,void*p,size_t n){memcpy(p,((memdev_t*)c)->bytes+(size_t)o,n);return 0;}
static int wr(void*c,uint64_t o,const void*p,size_t n){memdev_t*m=c;if(m->fail_write)return -1;memcpy(m->bytes+(size_t)o,p,n);return 0;}
static int fl(void*c){memdev_t*m=c;if(m->fail_flush)return -1;return 0;}
int main(void){
 memdev_t m={{0},0,0};nusantara_arm64_fm_storage_device_t d={&m,sizeof(m.bytes),rd,wr,fl};
 nusantara_arm64_fm_block_allocator_t a;nusantara_arm64_fm_allocator_transaction_t tx;
 uint8_t map[2],payload[64],journal_scratch[64],snapshot[2];uint64_t block=0;
 assert(nusantara_arm64_fm_allocator_init_v1(&a,&d,map,sizeof(map),16u,16u,2u)==NUSANTARA_ARM64_FM_ALLOC_OK);
 m.bytes[256]=0x03u; /* Initial formatted bitmap: metadata blocks 0 and 1 reserved. */
 assert(nusantara_arm64_fm_allocator_tx_init_v1(&tx,&a,256u,512u,128u,0u,payload,sizeof(payload),journal_scratch,sizeof(journal_scratch),snapshot,sizeof(snapshot))==NUSANTARA_ARM64_FM_ALLOC_TX_OK);
 assert(nusantara_arm64_fm_allocator_tx_recover_v1(&tx)==NUSANTARA_ARM64_FM_ALLOC_TX_OK);
 assert(nusantara_arm64_fm_block_alloc_tx_v1(&tx,&block)==NUSANTARA_ARM64_FM_ALLOC_TX_OK&&block==2u);
 assert(m.bytes[256]==0x07u);
 assert(nusantara_arm64_fm_block_free_tx_v1(&tx,2u)==NUSANTARA_ARM64_FM_ALLOC_TX_OK);
 assert(m.bytes[256]==0x03u);
 assert(nusantara_arm64_fm_block_free_tx_v1(&tx,0u)==NUSANTARA_ARM64_FM_ALLOC_TX_RESERVED);
 assert(nusantara_arm64_fm_block_alloc_tx_v1(&tx,&block)==NUSANTARA_ARM64_FM_ALLOC_TX_OK&&block==2u);
 m.fail_write=1;
 assert(nusantara_arm64_fm_block_free_tx_v1(&tx,2u)==NUSANTARA_ARM64_FM_ALLOC_TX_JOURNAL_ERROR);
 assert((map[0]&0x04u)!=0u);
 m.fail_write=0;memset(map,0,sizeof(map));
 assert(nusantara_arm64_fm_allocator_tx_recover_v1(&tx)==NUSANTARA_ARM64_FM_ALLOC_TX_OK);
 assert((map[0]&0x07u)==0x07u);
 assert(nusantara_arm64_fm_allocator_tx_init_v1(&tx,&a,256u,512u,128u,0u,payload,sizeof(payload),journal_scratch,sizeof(journal_scratch),snapshot,sizeof(snapshot))==NUSANTARA_ARM64_FM_ALLOC_TX_OK);
 assert(nusantara_arm64_fm_allocator_tx_init_v1(&tx,&a,512u,512u,128u,0u,payload,sizeof(payload),journal_scratch,sizeof(journal_scratch),snapshot,sizeof(snapshot))==NUSANTARA_ARM64_FM_ALLOC_TX_RANGE_ERROR);
 return 0;
}
