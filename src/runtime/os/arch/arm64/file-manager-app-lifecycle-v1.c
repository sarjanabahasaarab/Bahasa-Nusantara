/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-app-lifecycle-v1.h"
#include <string.h>
nusantara_arm64_fm_app_lifecycle_status_t
nusantara_arm64_fm_app_lifecycle_open_v1(
 nusantara_arm64_fm_app_lifecycle_v1_t *life,nusantara_arm64_window_manager_v1_t *windows,
 uint32_t workspace,nusantara_arm64_fm_renderer_mount_v1_t *renderer,
 nusantara_arm64_fm_boot_state_t *boot,nusantara_arm64_fm_store_t *store,
 nusantara_arm64_fm_controller_t *controller,nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll,uint32_t *out_window_id){
 size_t i;int existed=0;uint32_t id=0u;
 nusantara_arm64_start_menu_status_t launch;
 nusantara_arm64_fm_mount_gate_status_t mount;
 const nusantara_arm64_window_v1_t *window;
 if(!life||!windows||!renderer||!boot||!store||!controller||!interaction||!scroll||!out_window_id)
  return NUSANTARA_ARM64_FM_APP_LIFECYCLE_INVALID_ARGUMENT;
 if(life->active)return NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK;
 for(i=0u;i<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;i++)
  if(windows->windows[i].id&&windows->windows[i].workspace==workspace&&
     windows->windows[i].app_id==NUSANTARA_ARM64_APP_FILES)existed=1;
 launch=nusantara_arm64_desktop_start_menu_launch_v1(windows,
  NUSANTARA_ARM64_START_MENU_APP_FILES,workspace,&id);
 if(launch!=NUSANTARA_ARM64_START_MENU_OK||!id)
  return NUSANTARA_ARM64_FM_APP_LIFECYCLE_LAUNCH_ERROR;
 window=nusantara_arm64_window_get_v1(windows,id);
 if(!window||window->app_id!=NUSANTARA_ARM64_APP_FILES)
  return NUSANTARA_ARM64_FM_APP_LIFECYCLE_WRONG_APPLICATION;
 mount=nusantara_arm64_fm_renderer_mount_open_v1(renderer,boot,store,controller,interaction,scroll);
 if(mount!=NUSANTARA_ARM64_FM_MOUNT_GATE_OK){
  if(!existed&&nusantara_arm64_window_close_v1(windows,id)!=NUSANTARA_ARM64_WINDOW_OK)
   return NUSANTARA_ARM64_FM_APP_LIFECYCLE_ROLLBACK_ERROR;
  return NUSANTARA_ARM64_FM_APP_LIFECYCLE_MOUNT_ERROR;
 }
 life->windows=windows;life->renderer=renderer;life->window_id=id;
 life->workspace=workspace;life->active=1;*out_window_id=id;
 return NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK;
}
nusantara_arm64_fm_app_lifecycle_status_t
nusantara_arm64_fm_app_lifecycle_close_v1(nusantara_arm64_fm_app_lifecycle_v1_t *life){
 nusantara_arm64_fm_boot_state_t *boot;
 nusantara_arm64_fm_store_t *store;
 nusantara_arm64_fm_controller_t *controller;
 nusantara_arm64_fm_interaction_t *interaction;
 nusantara_arm64_fm_scroll_state_t *scroll;
 nusantara_arm64_fm_mount_gate_status_t detached;
 if(!life)return NUSANTARA_ARM64_FM_APP_LIFECYCLE_INVALID_ARGUMENT;
 if(!life->active||!life->windows||!life->renderer)
  return NUSANTARA_ARM64_FM_APP_LIFECYCLE_NOT_OPEN;
 boot=life->renderer->boot;store=life->renderer->store;
 controller=life->renderer->controller;interaction=life->renderer->interaction;
 scroll=life->renderer->scroll;
 detached=nusantara_arm64_fm_renderer_mount_close_v1(life->renderer);
 if(detached!=NUSANTARA_ARM64_FM_MOUNT_GATE_OK)
  return NUSANTARA_ARM64_FM_APP_LIFECYCLE_MOUNT_ERROR;
 if(nusantara_arm64_window_close_v1(life->windows,life->window_id)!=NUSANTARA_ARM64_WINDOW_OK){
  if(nusantara_arm64_fm_renderer_mount_open_v1(life->renderer,boot,store,controller,interaction,scroll)
      !=NUSANTARA_ARM64_FM_MOUNT_GATE_OK)
   return NUSANTARA_ARM64_FM_APP_LIFECYCLE_ROLLBACK_ERROR;
  return NUSANTARA_ARM64_FM_APP_LIFECYCLE_WINDOW_ERROR;
 }
 memset(life,0,sizeof(*life));return NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK;
}
