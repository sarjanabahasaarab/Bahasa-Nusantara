/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-directory-tx-v1.h"
#include <assert.h>
#include <string.h>
typedef struct persistence { nusantara_arm64_fm_store_t committed; int fail; unsigned calls; } persistence_t;
static int persist(void *ctx,const nusantara_arm64_fm_store_t *candidate){
 persistence_t*p=(persistence_t*)ctx;++p->calls;if(p->fail)return -1;p->committed=*candidate;return 0;
}
static int contains(const nusantara_arm64_fm_store_t*s,const char*path){
 size_t i;for(i=0;i<s->count;i++)if(strcmp(s->entries[i].path,path)==0)return 1;return 0;
}
int main(void){
 nusantara_arm64_fm_store_t store; persistence_t p; nusantara_arm64_fm_directory_tx_t tx;
 memset(&p,0,sizeof(p));
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/FOTO",NUSANTARA_ARM64_FM_DIRECTORY,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/FOTO/2026",NUSANTARA_ARM64_FM_DIRECTORY,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/FOTO/2026/IMG.NAS",NUSANTARA_ARM64_FM_FILE,4096)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/FOTO/2026/THUMB",NUSANTARA_ARM64_FM_DIRECTORY,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/FOTO/2026/THUMB/IMG.BIN",NUSANTARA_ARM64_FM_FILE,512)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_directory_tx_init_v1(&tx,&store,persist,&p)==NUSANTARA_ARM64_FM_DIR_TX_OK);
 assert(nusantara_arm64_fm_directory_delete_recursive_v1(&tx,"/")==NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH);
 assert(nusantara_arm64_fm_directory_delete_recursive_v1(&tx,"/FOTO/2026/IMG.NAS")==NUSANTARA_ARM64_FM_DIR_TX_NOT_DIRECTORY);
 p.fail=1;
 assert(nusantara_arm64_fm_directory_delete_recursive_v1(&tx,"/FOTO")==NUSANTARA_ARM64_FM_DIR_TX_COMMIT_FAILED);
 assert(store.count==5u && contains(&store,"/FOTO/2026/THUMB/IMG.BIN"));
 p.fail=0;
 assert(nusantara_arm64_fm_directory_delete_recursive_v1(&tx,"/FOTO")==NUSANTARA_ARM64_FM_DIR_TX_OK);
 assert(store.count==1u && strcmp(store.entries[0].path,"/")==0);
 assert(p.committed.count==1u && strcmp(p.committed.entries[0].path,"/")==0);
 assert(p.calls==2u);
 return 0;
}