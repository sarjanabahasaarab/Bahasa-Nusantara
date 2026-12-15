/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-operation-coordinator-v1.h"
nusantara_arm64_fm_status_t nusantara_arm64_fm_coordinator_refresh_v1(
 nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_interaction_t *ui,
 nusantara_arm64_fm_scroll_state_t *scroll,uint32_t w,uint32_t h) {
 nusantara_arm64_fm_status_t st;
 if(!c||!ui||!scroll||ui->controller!=c)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=nusantara_arm64_fm_controller_refresh_v1(c);
 if(st!=NUSANTARA_ARM64_FM_OK)return st;
 return nusantara_arm64_fm_runtime_sync_v1(c,ui,scroll,w,h);
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_coordinator_dispatch_v1(
 nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_interaction_t *ui,
 nusantara_arm64_fm_scroll_state_t *scroll,nusantara_arm64_fm_action_t action,
 const char *destination,const char *new_name,uint32_t w,uint32_t h) {
 nusantara_arm64_fm_status_t st,sync;
 if(!c||!ui||!scroll||ui->controller!=c)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=nusantara_arm64_fm_controller_dispatch_v1(c,action,destination,new_name);
 if(st!=NUSANTARA_ARM64_FM_OK)return st;
 (void)nusantara_arm64_fm_interaction_clear_selection_v1(ui);
 (void)nusantara_arm64_fm_interaction_close_context_v1(ui);
 ui->delete_confirmation_open=0;
 sync=nusantara_arm64_fm_runtime_sync_v1(c,ui,scroll,w,h);
 return sync;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_coordinator_confirm_delete_v1(
 nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_interaction_t *ui,
 nusantara_arm64_fm_scroll_state_t *scroll,uint32_t w,uint32_t h) {
 nusantara_arm64_fm_status_t st,sync;
 if(!c||!ui||!scroll||ui->controller!=c)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=nusantara_arm64_fm_interaction_confirm_delete_v1(ui);
 if(st!=NUSANTARA_ARM64_FM_OK)return st;
 sync=nusantara_arm64_fm_runtime_sync_v1(c,ui,scroll,w,h);
 return sync;
}
