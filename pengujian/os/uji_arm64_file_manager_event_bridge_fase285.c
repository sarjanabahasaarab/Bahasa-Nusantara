/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include "file-manager-event-bridge-v1.h"
static nusantara_arm64_fm_bridge_result_t send(
 nusantara_arm64_fm_event_bridge_t *b,nusantara_arm64_fm_bridge_event_kind_t kind,
 int x,int y,char ch) {
 nusantara_arm64_fm_bridge_event_t ev={kind,x,y,ch,0};
 nusantara_arm64_fm_bridge_result_t result=NUSANTARA_ARM64_FM_BRIDGE_IGNORED;
 assert(nusantara_arm64_fm_event_bridge_dispatch_v1(b,1280u,800u,&ev,&result)==NUSANTARA_ARM64_FM_BRIDGE_OK);
 return result;
}
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_dialogs_t dialogs;
 nusantara_arm64_fm_event_bridge_t bridge;
 const char *dest="/ARSIP";size_t i;
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/ARSIP",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/DOKUMEN/CATATAN.TXT",NUSANTARA_ARM64_FM_FILE,18u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/DOKUMEN")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&interaction,&controller)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_dialogs_init_v1(&dialogs,&controller)==NUSANTARA_ARM64_FM_DIALOG_OK);
 assert(nusantara_arm64_fm_event_bridge_init_v1(&bridge,&interaction,&dialogs)==NUSANTARA_ARM64_FM_BRIDGE_OK);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&interaction,0u)==NUSANTARA_ARM64_FM_OK);
 assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE,1040,180,0)==NUSANTARA_ARM64_FM_BRIDGE_DIALOG_OPENED);
 assert(dialogs.open&&dialogs.action==NUSANTARA_ARM64_FM_ACTION_COPY);
 assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE,500,420,0)==NUSANTARA_ARM64_FM_BRIDGE_IGNORED);
 for(i=0u;dest[i];i++)
  assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_CHARACTER,0,0,dest[i])==NUSANTARA_ARM64_FM_BRIDGE_DIALOG_EDITED);
 assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_BACKSPACE,0,0,0)==NUSANTARA_ARM64_FM_BRIDGE_DIALOG_EDITED);
 assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_CHARACTER,0,0,'P')==NUSANTARA_ARM64_FM_BRIDGE_DIALOG_EDITED);
 assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE,780,490,0)==NUSANTARA_ARM64_FM_BRIDGE_DIALOG_CONFIRMED);
 assert(!dialogs.open&&store.count==4u);
 assert(nusantara_arm64_fm_controller_refresh_v1(&controller)==NUSANTARA_ARM64_FM_OK);
 assert(controller.item_count==2u);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&interaction,0u)==NUSANTARA_ARM64_FM_OK);
 assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE,1040,180,0)==NUSANTARA_ARM64_FM_BRIDGE_DIALOG_OPENED);
 assert(send(&bridge,NUSANTARA_ARM64_FM_BRIDGE_ESCAPE,0,0,0)==NUSANTARA_ARM64_FM_BRIDGE_DIALOG_CANCELLED);
 assert(!dialogs.open);
 assert(nusantara_arm64_fm_event_bridge_dispatch_v1(&bridge,320u,200u,
  &(nusantara_arm64_fm_bridge_event_t){NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE,0,0,0,0},
  &(nusantara_arm64_fm_bridge_result_t){0})==NUSANTARA_ARM64_FM_BRIDGE_INVALID_ARGUMENT);
 return 0;
}
