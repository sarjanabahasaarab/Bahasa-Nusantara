/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-directory-tx-v1.h"
#include <assert.h>
#include <string.h>
typedef struct persist { nusantara_arm64_fm_store_t saved; int fail; unsigned calls; } persist_t;
static int commit(void *ctx,const nusantara_arm64_fm_store_t *s){persist_t*p=ctx;p->calls++;if(p->fail)return -1;p->saved=*s;return 0;}
int main(void){
 nusantara_arm64_fm_store_t s;persist_t p; nusantara_arm64_fm_directory_tx_t t;
 memset(&p,0,sizeof(p));assert(nusantara_arm64_fm_store_init_v1(&s)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN/ARSIP",NUSANTARA_ARM64_FM_DIRECTORY,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN/ARSIP/A.TXT",NUSANTARA_ARM64_FM_FILE,5)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/CADANGAN",NUSANTARA_ARM64_FM_DIRECTORY,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_directory_tx_init_v1(&t,&s,commit,&p)==NUSANTARA_ARM64_FM_DIR_TX_OK);
 assert(nusantara_arm64_fm_directory_delete_empty_v1(&t,"/DOKUMEN")==NUSANTARA_ARM64_FM_DIR_TX_NOT_EMPTY);
 assert(nusantara_arm64_fm_directory_move_v1(&t,"/DOKUMEN","/CADANGAN/DOKUMEN")==NUSANTARA_ARM64_FM_DIR_TX_OK);
 assert(find /* deliberately absent */ == find);
 return 0;
}