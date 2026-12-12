/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-metadata-tx-v1.h"
#include <assert.h>
#include <string.h>
typedef struct memdev { uint8_t bytes[65536]; int fail_write; } memdev_t;
static int rd(void *c,uint64_t o,void *p,size_t n){memcpy(p,((memdev_t*)c)->bytes+(size_t)o,n);return 0;}
static int wr(void *c,uint64_t o,const void *p,size_t n){memdev_t*m=c;if(m->fail_write)return -1;memcpy(m->bytes+(size_t)o,p,n);return 0;}
static int fl(void *c){(void)c;return 0;}
int main(void){
 memdev_t m={{0},0};nusantara_arm64_fm_storage_device_t d={&m,sizeof(m.bytes),rd,wr,fl};
 nusantara_arm64_fm_store_t store; nusantara_arm64_fm_metadata_tx_t tx;
 uint8_t payload[26000],scratch[26028];
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_metadata_tx_init_v1(&tx,&store,&d,1024u,32768u,28672u,0u,payload,sizeof(payload),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(nusantara_arm64_fm_metadata_tx_add_v1(&tx,"/DOCS",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(nusantara_arm64_fm_metadata_tx_add_v1(&tx,"/DOCS/NOTE.TXT",NUSANTARA_ARM64_FM_FILE,17u)==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(nusantara_arm64_fm_metadata_tx_copy_v1(&tx,"/DOCS/NOTE.TXT","/DOCS/COPY.TXT")==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(nusantara_arm64_fm_metadata_tx_rename_v1(&tx,"/DOCS/COPY.TXT","FINAL.TXT")==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(nusantara_arm64_fm_metadata_tx_move_v1(&tx,"/DOCS/FINAL.TXT","/FINAL.TXT")==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(nusantara_arm64_fm_metadata_tx_delete_v1(&tx,"/FINAL.TXT")==NUSANTARA_ARM64_FM_META_TX_OK);
 memset(&store,0,sizeof(store));
 assert(nusantara_arm64_fm_metadata_tx_recover_v1(&tx)==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(store.count==3u && strcmp(store.entries[2].path,"/DOCS/NOTE.TXT")==0);
 m.fail_write=1;
 assert(nusantara_arm64_fm_metadata_tx_delete_v1(&tx,"/DOCS/NOTE.TXT")==NUSANTARA_ARM64_FM_META_TX_JOURNAL_ERROR);
 assert(store.count==3u);
 m.fail_write=0;
 assert(nusantara_arm64_fm_metadata_tx_recover_v1(&tx)==NUSANTARA_ARM64_FM_META_TX_OK);
 assert(store.count==3u);
 assert(nusantara_arm64_fm_metadata_tx_init_v1(&tx,&store,&d,32768u,32768u,28672u,0u,payload,sizeof(payload),scratch,sizeof(scratch))==NUSANTARA_ARM64_FM_META_TX_RANGE_ERROR);
 return 0;
}