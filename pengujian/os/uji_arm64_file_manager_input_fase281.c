/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include "file-manager-input-v1.h"
int main(void) {
 nusantara_arm64_fm_store_t store;nusantara_arm64_fm_controller_t ctl;
 nusantara_arm64_fm_interaction_t ui;nusantara_arm64_fm_input_event_t ev;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/A.TXT",NUSANTARA_ARM64_FM_FILE,1u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/B.TXT",NUSANTARA_ARM64_FM_FILE,2u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&ctl,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&ui,&ctl)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,250,190,0,&ev)==NUSANTARA_ARM64_FM_OK);
 assert(ev.result==NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED&&ev.item_index==0u&&ui.selection_count==1u);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,250,306,1,&ev)==NUSANTARA_ARM64_FM_OK);
 assert(ev.result==NUSANTARA_ARM64_FM_INPUT_ITEM_SELECTED&&ui.selection_count==2u);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,1u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,1040,180,0,&ev)==NUSANTARA_ARM64_FM_OK);
 assert(ev.result==NUSANTARA_ARM64_FM_INPUT_ACTION_READY&&ev.action==NUSANTARA_ARM64_FM_ACTION_DELETE&&ui.delete_confirmation_open);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,500,500,0,&ev)==NUSANTARA_ARM64_FM_OK);
 assert(ev.result==NUSANTARA_ARM64_FM_INPUT_DELETE_CANCELLED&&ctl.item_count==2u);
 assert(nusantara_arm64_fm_interaction_clear_selection_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,1040,195,0,&ev)==NUSANTARA_ARM64_FM_OK);
 assert(ev.result==NUSANTARA_ARM64_FM_INPUT_ACTION_READY&&ev.action==NUSANTARA_ARM64_FM_ACTION_COPY);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,1040,258,0,&ev)==NUSANTARA_ARM64_FM_OK);
 assert(ev.result==NUSANTARA_ARM64_FM_INPUT_ACTION_READY&&ev.action==NUSANTARA_ARM64_FM_ACTION_DELETE&&ui.delete_confirmation_open);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,650,470,0,&ev)==NUSANTARA_ARM64_FM_OK);
 assert(ev.result==NUSANTARA_ARM64_FM_INPUT_DELETE_COMPLETED&&ctl.item_count==1u);
 assert(nusantara_arm64_fm_pointer_release_v1(&ui,1280u,800u,-1,10,0,&ev)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 return 0;
}
