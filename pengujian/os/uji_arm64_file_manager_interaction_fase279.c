/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/arm64/file-manager-interaction-v1.h"
#include <assert.h>
#include <string.h>
int main(void) {
 nusantara_arm64_fm_store_t store;nusantara_arm64_fm_controller_t controller;nusantara_arm64_fm_interaction_t ui;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/A.TXT",NUSANTARA_ARM64_FM_FILE,10u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/B.TXT",NUSANTARA_ARM64_FM_FILE,20u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/C.TXT",NUSANTARA_ARM64_FM_FILE,30u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&ui,&controller)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_select_v1(&ui,0u,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_select_v1(&ui,1u,1)==NUSANTARA_ARM64_FM_OK&&ui.selection_count==2u);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,1u)==NUSANTARA_ARM64_FM_OK);
 assert(ui.context_menu_open&&ui.context_menu_flags==NUSANTARA_ARM64_FM_MENU_DELETE);
 assert(nusantara_arm64_fm_interaction_request_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK&&ui.delete_confirmation_open);
 assert(nusantara_arm64_fm_interaction_cancel_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK&&controller.item_count==3u);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_request_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_confirm_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(controller.item_count==1u&&ui.selection_count==0u);
 assert(strcmp(controller.items[0].name,"C.TXT")==0);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(ui.context_menu_flags==(NUSANTARA_ARM64_FM_MENU_COPY|NUSANTARA_ARM64_FM_MENU_MOVE|NUSANTARA_ARM64_FM_MENU_RENAME|NUSANTARA_ARM64_FM_MENU_DELETE));
 assert(nusantara_arm64_fm_interaction_request_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_cancel_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(controller.item_count==1u);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_request_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_confirm_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(controller.item_count==0u&&ui.selection_count==0u&&!ui.delete_confirmation_open);
 assert(nusantara_arm64_fm_interaction_confirm_delete_v1(&ui)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_interaction_select_v1(&ui,99u,0)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 return 0;
}
