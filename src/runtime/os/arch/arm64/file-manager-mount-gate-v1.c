/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-mount-gate-v1.h"
#include <string.h>
nusantara_arm64_fm_mount_gate_status_t nusantara_arm64_fm_mount_gate_open_v1(
 nusantara_arm64_fm_mount_gate_t *gate,const nusantara_arm64_fm_boot_state_t *boot,
 nusantara_arm64_fm_store_t *store,nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,nusantara_arm64_fm_scroll_state_t *scroll,
 nusantara_arm64_fm_mount_bind_fn_v1 bind,void *context){
 if(!gate||!boot||!store||!controller||!interaction||!scroll||!bind)
  return NUSANTARA_ARM64_FM_MOUNT_GATE_INVALID_ARGUMENT;
 if(gate->active)return NUSANTARA_ARM64_FM_MOUNT_GATE_ALREADY_OPEN;
 if(!boot->mounted||!boot->device||!boot->allocator.bitmap)
  return NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_MOUNTED;
 if(controller->store!=store||interaction->controller!=controller)
  return NUSANTARA_ARM64_FM_MOUNT_GATE_MODEL_MISMATCH;
 if(!bind(controller,interaction,scroll,context))
  return NUSANTARA_ARM64_FM_MOUNT_GATE_BIND_FAILED;
 gate->bind=bind;gate->context=context;gate->active=1;
 return NUSANTARA_ARM64_FM_MOUNT_GATE_OK;
}
nusantara_arm64_fm_mount_gate_status_t nusantara_arm64_fm_mount_gate_close_v1(
 nusantara_arm64_fm_mount_gate_t *gate){
 if(!gate)return NUSANTARA_ARM64_FM_MOUNT_GATE_INVALID_ARGUMENT;
 if(!gate->active||!gate->bind)return NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_OPEN;
 if(!gate->bind(NULL,NULL,NULL,gate->context))
  return NUSANTARA_ARM64_FM_MOUNT_GATE_BIND_FAILED;
 memset(gate,0,sizeof(*gate));
 return NUSANTARA_ARM64_FM_MOUNT_GATE_OK;
}
