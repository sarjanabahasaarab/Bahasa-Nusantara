/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include "file-manager-dialog-input-v1.h"
static nusantara_arm64_fm_dialog_input_result_t send(
 nusantara_arm64_fm_dialog_input_t *in,nusantara_arm64_fm_dialogs_t *d,
 nusantara_arm64_fm_dialog_input_kind_t kind,int x,int y,char ch) {
 nusantara_arm64_fm_dialog_input_event_t ev={kind,x,y,ch};
 nusantara_arm64_fm_dialog_input_result_t result=NUSANTARA_ARM64_FM_DIALOG_INPUT_IGNORED;
 assert(nusantara_arm64_fm_dialog_input_dispatch_v1(in,d,1280u,800u,&ev,&result)==NUSANTARA_ARM64_FM_DIALOG_OK);
 return result;
}
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_dialogs_t dialogs;
 nusantara_arm64_fm_dialog_input_t input;
 const char *dest="/ARSIP",*name="CATATAN-BARU.TXT";size_t i;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/ARSIP",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/CATATAN.TXT",NUSANTARA_ARM64_FM_FILE,16u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_select_v1(&controller,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialogs_init_v1(&dialogs,&controller)==NUSANTARA_ARM64_FM_DIALOG_OK);
 nusantara_arm64_fm_dialog_input_init_v1(&input);
 assert(nusantara_arm64_fm_dialog_begin_v1(&dialogs,NUSANTARA_ARM64_FM_ACTION_COPY)==NUSANTARA_ARM64_FM_DIALOG_OK);
 (void)send(&input,&dialogs,NUSANTARA_ARM64_FM_DIALOG_POINTER,500,420,0);
 for(i=0u;dest[i];i++)assert(send(&input,&dialogs,NUSANTARA_ARM64_FM_DIALOG_CHARACTER,0,0,dest[i])==NUSANTARA_ARM64_FM_DIALOG_INPUT_EDITED);
 assert(send(&input,&dialogs,NUSANTARA_ARM64_FM_DIALOG_POINTER,780,490,0)==NUSANTARA_ARM64_FM_DIALOG_INPUT_CONFIRMED);
 assert(store.count==4u);
 assert(nusantara_arm64_fm_controller_refresh_v1(&controller)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_select_v1(&controller,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialog_begin_v1(&dialogs,NUSANTARA_ARM64_FM_ACTION_RENAME)==NUSANTARA_ARM64_FM_DIALOG_OK);
 (void)send(&input,&dialogs,NUSANTARA_ARM64_FM_DIALOG_POINTER,500,420,0);
 for(i=0u;name[i];i++)assert(send(&input,&dialogs,NUSANTARA_ARM64_FM_DIALOG_CHARACTER,0,0,name[i])==NUSANTARA_ARM64_FM_DIALOG_INPUT_EDITED);
 assert(send(&input,&dialogs,NUSANTARA_ARM64_FM_DIALOG_ENTER,0,0,0)==NUSANTARA_ARM64_FM_DIALOG_INPUT_CONFIRMED);
 assert(store.count==4u);
 assert(nusantara_arm64_fm_controller_refresh_v1(&controller)==NUSANTARA_ARM64_FM_OK);
 assert(controller.item_count==1u);
 assert(nusantara_arm64_fm_dialog_begin_v1(&dialogs,NUSANTARA_ARM64_FM_ACTION_COPY)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(send(&input,&dialogs,NUSANTARA_ARM64_FM_DIALOG_ESCAPE,0,0,0)==NUSANTARA_ARM64_FM_DIALOG_INPUT_CANCELLED);
 assert(!dialogs.open);
 return 0;
}
