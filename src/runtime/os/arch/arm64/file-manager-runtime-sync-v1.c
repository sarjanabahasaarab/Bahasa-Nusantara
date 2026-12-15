/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-runtime-sync-v1.h"
#include <string.h>
nusantara_arm64_fm_status_t nusantara_arm64_fm_runtime_sync_v1(
 nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll,
 uint32_t width,uint32_t height) {
 nusantara_arm64_fm_scroll_state_t next_scroll;
 size_t i,first=NUSANTARA_ARM64_FM_SELECTION_MAX;
 size_t selected_count=0u;
 if(!controller||!interaction||!scroll||interaction->controller!=controller||
    controller->item_count>NUSANTARA_ARM64_FM_VIEW_MAX||
    width==0u||height==0u)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 next_scroll=*scroll;
 if(nusantara_arm64_fm_scroll_sync_v1(&next_scroll,width,height,
      controller->item_count)!=NUSANTARA_ARM64_FM_SCROLL_OK)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 for(i=0u;i<NUSANTARA_ARM64_FM_SELECTION_MAX;i++) {
  if(i>=controller->item_count)interaction->selected[i]=0u;
  else if(interaction->selected[i]) {
   if(first==NUSANTARA_ARM64_FM_SELECTION_MAX)first=i;
   ++selected_count;
  }
 }
 interaction->selection_count=selected_count;
 if(selected_count==0u) {
  controller->has_selection=0;
  controller->selected_index=0u;
  interaction->context_menu_open=0;
  interaction->context_menu_flags=0u;
  interaction->delete_confirmation_open=0;
 } else {
  controller->has_selection=1;
  controller->selected_index=first;
  if(interaction->context_index>=controller->item_count) {
   interaction->context_menu_open=0;
   interaction->context_menu_flags=0u;
  }
 }
 *scroll=next_scroll;
 return NUSANTARA_ARM64_FM_OK;
}
