/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-runtime-sync-v1.h"
#include <assert.h>
#include <string.h>
int main(void) {
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_scroll_state_t scroll;
 memset(&scroll,0,sizeof(scroll));
 assert(nusantara_arm64_fm_store_init_v1(&store)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/dokumen",
  NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/dokumen/a.txt",
  NUSANTARA_ARM64_FM_FILE,12u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&store,"/dokumen/b.txt",
  NUSANTARA_ARM64_FM_FILE,24u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_init_v1(&controller,&store,"/dokumen")
  ==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_interaction_init_v1(&interaction,&controller)
  ==NUSANTARA_ARM64_FM_OK);
 assert(controller.item_count==2u);
 assert(nusantara_arm64_fm_interaction_select_v1(&interaction,1u,0)
  ==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_runtime_sync_v1(&controller,&interaction,&scroll,
  700u,500u)==NUSANTARA_ARM64_FM_OK);
 assert(controller.has_selection==1&&controller.selected_index==1u);
 assert(interaction.selection_count==1u&&scroll.total_items==2u);
 assert(nusantara_arm64_fm_delete_file_v1(&store,"/dokumen/b.txt")
  ==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_controller_refresh_v1(&controller)
  ==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_runtime_sync_v1(&controller,&interaction,&scroll,
  700u,500u)==NUSANTARA_ARM64_FM_OK);
 assert(interaction.selection_count==0u&&controller.has_selection==0);
 assert(scroll.total_items==1u&&scroll.first_item==0u);
 assert(nusantara_arm64_fm_runtime_sync_v1(&controller,&interaction,&scroll,
  0u,500u)==NUSANTARA_ARM64_FM_INVALID_ARGUMENT);
 return 0;
}
