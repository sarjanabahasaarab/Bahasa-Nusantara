/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/arm64/file-manager-actions-v1.h"
#include <assert.h>
#include <string.h>
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t ui;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/GAMBAR",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/NOTA.TXT",NUSANTARA_ARM64_FM_FILE,512u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/ARSIP",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&ui,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(ui.item_count==2u&&strcmp(ui.items[0].name,"NOTA.TXT")==0);
 assert(nusantara_arm64_fm_controller_dispatch_v1(&ui,NUSANTARA_ARM64_FM_ACTION_DELETE,0,0)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_controller_select_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_dispatch_v1(&ui,NUSANTARA_ARM64_FM_ACTION_COPY,"/GAMBAR",0)==NUSANTARA_ARM64_FM_OK);
 assert(ui.item_count==2u);
 assert(nusantara_arm64_fm_controller_select_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_dispatch_v1(&ui,NUSANTARA_ARM64_FM_ACTION_MOVE,"/GAMBAR",0)==NUSANTARA_ARM64_FM_OK);
 assert(ui.item_count==1u&&strcmp(ui.items[0].name,"ARSIP")==0);
 assert(nusantara_arm64_fm_controller_init_v1(&ui,&store,"/GAMBAR")==NUSANTARA_ARM64_FM_OK);
 assert(ui.item_count==2u);
 assert(nusantara_arm64_fm_controller_select_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_dispatch_v1(&ui,NUSANTARA_ARM64_FM_ACTION_RENAME,0,"FOTO.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(strcmp(ui.items[0].name,"FOTO.TXT")==0);
 assert(nusantara_arm64_fm_controller_select_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_dispatch_v1(&ui,NUSANTARA_ARM64_FM_ACTION_DELETE,0,0)==NUSANTARA_ARM64_FM_OK);
 assert(ui.item_count==1u&&strcmp(ui.items[0].name,"NOTA.TXT")==0);
 assert(nusantara_arm64_fm_controller_select_v1(&ui,99u)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_controller_dispatch_v1(&ui,(nusantara_arm64_fm_action_t)99,"/GAMBAR",0)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_controller_init_v1(&ui,&store,"/TIDAK-ADA")==NUSANTARA_ARM64_FM_NOT_FOUND);
 return 0;
}
