/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <string.h>
#include "file-manager-dialogs-v1.h"
int main(void) {
 nusantara_arm64_fm_store_t store;nusantara_arm64_fm_controller_t c;
 nusantara_arm64_fm_dialogs_t d;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/ARSIP",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/CATATAN.TXT",NUSANTARA_ARM64_FM_FILE,73u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&c,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_select_v1(&c,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialogs_init_v1(&d,&c)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_begin_v1(&d,NUSANTARA_ARM64_FM_ACTION_COPY)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_set_destination_v1(&d,"/TIDAK-ADA")==NUSANTARA_ARM64_FM_DIALOG_INVALID_DESTINATION);
 assert(nusantara_arm64_fm_dialog_set_destination_v1(&d,"/ARSIP")==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_confirm_v1(&d)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(!d.open&&store.count==5u&&strcmp(store.entries[4].path,"/ARSIP/CATATAN.TXT")==0);
 assert(nusantara_arm64_fm_controller_init_v1(&c,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_select_v1(&c,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialog_begin_v1(&d,NUSANTARA_ARM64_FM_ACTION_MOVE)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_set_destination_v1(&d,"/ARSIP")==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_confirm_v1(&d)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(store.count==5u&&strcmp(store.entries[3].path,"/ARSIP/CATATAN.TXT")==0);
 assert(nusantara_arm64_fm_controller_init_v1(&c,&store,"/ARSIP")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_select_v1(&c,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialog_begin_v1(&d,NUSANTARA_ARM64_FM_ACTION_RENAME)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_set_name_v1(&d,"../RUSAK")==NUSANTARA_ARM64_FM_DIALOG_INVALID_NAME);
 assert(nusantara_arm64_fm_dialog_set_name_v1(&d,"ARSIP-BARU.TXT")==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_confirm_v1(&d)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(strcmp(store.entries[3].path,"/ARSIP/ARSIP-BARU.TXT")==0);
 assert(nusantara_arm64_fm_controller_init_v1(&c,&store,"/ARSIP")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_select_v1(&c,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialog_begin_v1(&d,NUSANTARA_ARM64_FM_ACTION_RENAME)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_dialog_cancel_v1(&d)==NUSANTARA_ARM64_FM_DIALOG_OK&&!d.open);
 assert(nusantara_arm64_fm_dialog_confirm_v1(&d)==NUSANTARA_ARM64_FM_DIALOG_NOT_OPEN);
 return 0;
}
