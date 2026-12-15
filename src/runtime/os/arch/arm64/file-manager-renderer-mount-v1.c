/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-renderer-mount-v1.h"
#include "desktop-window-renderer-v1.h"
#include <string.h>
static int renderer_bind(nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,nusantara_arm64_fm_scroll_state_t *scroll,
 void *context){
 nusantara_arm64_window_renderer_status_t status;(void)context;
 status=nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(controller,interaction,scroll);
 return status==NUSANTARA_ARM64_WINDOW_RENDERER_OK;
}
nusantara_arm64_fm_mount_gate_status_t
nusantara_arm64_fm_renderer_mount_open_v1(
 nusantara_arm64_fm_renderer_mount_v1_t *runtime,nusantara_arm64_fm_boot_state_t *boot,
 nusantara_arm64_fm_store_t *store,nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,nusantara_arm64_fm_scroll_state_t *scroll){
 nusantara_arm64_fm_mount_gate_status_t status;
 if(!runtime)return NUSANTARA_ARM64_FM_MOUNT_GATE_INVALID_ARGUMENT;
 if(runtime->gate.active)return NUSANTARA_ARM64_FM_MOUNT_GATE_ALREADY_OPEN;
 status=nusantara_arm64_fm_mount_gate_open_v1(&runtime->gate,boot,store,controller,
  interaction,scroll,renderer_bind,runtime);
 if(status!=NUSANTARA_ARM64_FM_MOUNT_GATE_OK)return status;
 runtime->boot=boot;runtime->store=store;runtime->controller=controller;
 runtime->interaction=interaction;runtime->scroll=scroll;
 return NUSANTARA_ARM64_FM_MOUNT_GATE_OK;
}
nusantara_arm64_fm_mount_gate_status_t
nusantara_arm64_fm_renderer_mount_close_v1(nusantara_arm64_fm_renderer_mount_v1_t *runtime){
 nusantara_arm64_fm_mount_gate_status_t status;
 if(!runtime)return NUSANTARA_ARM64_FM_MOUNT_GATE_INVALID_ARGUMENT;
 status=nusantara_arm64_fm_mount_gate_close_v1(&runtime->gate);
 if(status!=NUSANTARA_ARM64_FM_MOUNT_GATE_OK)return status;
 runtime->boot=NULL;runtime->store=NULL;runtime->controller=NULL;
 runtime->interaction=NULL;runtime->scroll=NULL;
 return NUSANTARA_ARM64_FM_MOUNT_GATE_OK;
}
