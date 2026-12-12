/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-start-menu-launch-v1.h"
#include <string.h>
static int luncurkan(nusantara_arm64_start_menu_app_t app,void *context){
 nusantara_arm64_fm_start_menu_launch_v1_t *bridge=(nusantara_arm64_fm_start_menu_launch_v1_t *)context;
 uint32_t window_id=0u;
 if(!bridge||!bridge->windows)return 0;
 if(app==NUSANTARA_ARM64_START_MENU_APP_FILES){
  nusantara_arm64_fm_app_lifecycle_status_t status;
  if(!bridge->lifecycle||!bridge->renderer||!bridge->boot||!bridge->store||
     !bridge->controller||!bridge->interaction||!bridge->scroll)return 0;
  status=nusantara_arm64_fm_app_lifecycle_open_v1(bridge->lifecycle,bridge->windows,
   bridge->workspace,bridge->renderer,bridge->boot,bridge->store,bridge->controller,
   bridge->interaction,bridge->scroll,&window_id);
  if(status!=NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK)return 0;
  if(bridge->files_launches!=UINT64_MAX)++bridge->files_launches;
 }else{
  if(nusantara_arm64_desktop_start_menu_launch_v1(bridge->windows,app,
      bridge->workspace,&window_id)!=NUSANTARA_ARM64_START_MENU_OK)return 0;
  if(bridge->other_launches!=UINT64_MAX)++bridge->other_launches;
 }
 bridge->last_window_id=window_id;
 return window_id!=0u;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_init_v1(nusantara_arm64_fm_start_menu_launch_v1_t *bridge,
 uint32_t width,uint32_t height,uint32_t workspace,nusantara_arm64_fm_app_lifecycle_v1_t *life,
 nusantara_arm64_window_manager_v1_t *windows,nusantara_arm64_fm_renderer_mount_v1_t *renderer,
 nusantara_arm64_fm_boot_state_t *boot,nusantara_arm64_fm_store_t *store,
 nusantara_arm64_fm_controller_t *controller,nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll){
 if(!bridge||!windows||!width||!height)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 memset(bridge,0,sizeof(*bridge));bridge->lifecycle=life;bridge->windows=windows;
 bridge->renderer=renderer;bridge->boot=boot;bridge->store=store;bridge->controller=controller;
 bridge->interaction=interaction;bridge->scroll=scroll;bridge->workspace=workspace;
 return nusantara_arm64_desktop_start_menu_actions_init_v1(&bridge->actions,width,height,luncurkan,bridge);
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_set_open_v1(nusantara_arm64_fm_start_menu_launch_v1_t *bridge,int open){
 if(!bridge)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 return nusantara_arm64_desktop_start_menu_actions_set_open_v1(&bridge->actions,open);
}
static void terima_klik_atas(int32_t x,int32_t y,void *context){
 nusantara_arm64_fm_start_menu_launch_v1_t *bridge=(nusantara_arm64_fm_start_menu_launch_v1_t *)context;
 nusantara_arm64_start_menu_app_t selected;
 if(!bridge||!bridge->actions.is_open)return;
 bridge->last_dispatch_status=(int)nusantara_arm64_fm_start_menu_launch_dispatch_v1(bridge,x,y,&selected);
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_attach_input_v1(nusantara_arm64_fm_start_menu_launch_v1_t *bridge,
 nusantara_arm64_desktop_input_router_v1_t *router){
 if(!bridge||!router)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 if(nusantara_arm64_desktop_input_set_pointer_up_handler_v1(router,terima_klik_atas,bridge)!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)
  return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 return NUSANTARA_ARM64_START_MENU_OK;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_dispatch_v1(nusantara_arm64_fm_start_menu_launch_v1_t *bridge,
 int32_t x,int32_t y,nusantara_arm64_start_menu_app_t *selected){
 nusantara_arm64_start_menu_status_t status;
 if(!bridge)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 status=nusantara_arm64_desktop_start_menu_actions_dispatch_v1(&bridge->actions,x,y,selected);
 if(status!=NUSANTARA_ARM64_START_MENU_OK&&status!=NUSANTARA_ARM64_START_MENU_NOT_FOUND&&
    bridge->launch_failures!=UINT64_MAX)++bridge->launch_failures;
 return status;
}
