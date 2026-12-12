/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-operation-coordinator-v1.h"
#include <assert.h>
#include <string.h>
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t c;
 nusantara_arm64_fm_interaction_t ui;
 nusantara_arm64_fm_scroll_state_t scroll;
 memset(&scroll,0,sizeof(scroll));
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/folder",
  NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/backup",\n  NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);\n assert(nusantara_arm64_fm_add_entry_v1(&store,"/folder/a.txt",
  NUSANTARA_ARM64_FM_FILE,10u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/folder/b.txt",
  NUSANTARA_ARM64_FM_FILE,20u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&c,&store,"/folder")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&ui,&c)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_coordinator_refresh_v1(&c,&ui,&scroll,640u,480u)==NUSANTARA_ARM64_FM_OK);
 assert(scroll.total_items==2u);
 assert(nusantara_arm64_fm_interaction_select_v1(&ui,0u,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_runtime_sync_v1(&c,&ui,&scroll,640u,480u)==NUSANTARA_ARM64_FM_OK);
 assert(c.has_selection==1&&c.selected_index==0u);
 assert(nusantara_arm64_fm_coordinator_dispatch_v1(&c,&ui,&scroll,
  NUSANTARA_ARM64_FM_ACTION_COPY,"/backup",0,640u,480u)==NUSANTARA_ARM64_FM_OK);
 assert(store.count==5u&&c.item_count==2u);
 assert(ui.selection_count==0u&&c.has_selection==0);
 assert(scroll.total_items==2u);
 assert(nusantara_arm64_fm_interaction_select_v1(&ui,1u,0)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_open_context_v1(&ui,1u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_request_delete_v1(&ui)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_coordinator_confirm_delete_v1(&c,&ui,&scroll,640u,480u)==NUSANTARA_ARM64_FM_OK);
 assert(store.count==4u&&c.item_count==1u);
 assert(ui.selection_count==0u&&ui.delete_confirmation_open==0);
 assert(scroll.total_items==2u);
 assert(nusantara_arm64_fm_coordinator_dispatch_v1(&c,&ui,&scroll,
  NUSANTARA_ARM64_FM_ACTION_RENAME,0,"nama-baru.txt",640u,480u)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_coordinator_refresh_v1(&c,&ui,&scroll,0u,480u)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 return 0;
}
