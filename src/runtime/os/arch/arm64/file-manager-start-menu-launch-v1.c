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
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_taskbar_hit_test_v1(uint32_t sw,uint32_t sh,
 int32_t x,int32_t y,int *hit){
 uint32_t dock_w,dock_x,dock_y,count,slot,icon_x;
 if(!hit||sw<320u||sh<200u)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 *hit=0;dock_w=sw<360u?(sw>24u?sw-24u:sw):336u;
 dock_x=(sw-dock_w)/2u;dock_y=sh>60u?sh-58u:sh-1u;
 count=sw<360u?4u:6u;slot=dock_w/(count+1u);if(slot<12u)slot=12u;
 icon_x=dock_x+slot/2u;
 if(x>=0&&y>=0&&(uint32_t)x>=icon_x&&(uint32_t)x<icon_x+20u&&
    (uint32_t)y>=dock_y+12u&&(uint32_t)y<dock_y+32u)*hit=1;
 return NUSANTARA_ARM64_START_MENU_OK;
}
static int terima_klik_atas(int32_t x,int32_t y,void *context){
 nusantara_arm64_fm_start_menu_launch_v1_t *bridge=(nusantara_arm64_fm_start_menu_launch_v1_t *)context;
 nusantara_arm64_start_menu_app_t selected;
 int logo_hit=0;
 if(!bridge)return 0;
 if(nusantara_arm64_fm_start_menu_launch_taskbar_hit_test_v1(
    bridge->actions.screen_width,bridge->actions.screen_height,x,y,&logo_hit)==
    NUSANTARA_ARM64_START_MENU_OK&&logo_hit){
  (void)nusantara_arm64_fm_start_menu_launch_set_open_v1(bridge,!bridge->actions.is_open);
  bridge->last_dispatch_status=NUSANTARA_ARM64_START_MENU_OK;
  return 1;
 }
 {\n  uint32_t taskbar_window_id=0u;\n  nusantara_arm64_desktop_taskbar_status_t taskbar_status=\n   nusantara_arm64_desktop_taskbar_activate_at_v1(bridge->windows,bridge->workspace,\n    x,y,&taskbar_window_id);\n  if(taskbar_status==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK){\n   bridge->last_taskbar_window_id=taskbar_window_id;\n   if(bridge->taskbar_activations!=UINT64_MAX)++bridge->taskbar_activations;\n   if(bridge->actions.is_open)\n    (void)nusantara_arm64_fm_start_menu_launch_set_open_v1(bridge,0);\n   bridge->last_dispatch_status=NUSANTARA_ARM64_START_MENU_OK;\n   return 1;\n  }\n  if(taskbar_status!=NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND&&\n     bridge->taskbar_failures!=UINT64_MAX)++bridge->taskbar_failures;\n }\n if(!bridge->actions.is_open)return 0;
 if(x<0||y<0||(uint32_t)x>=bridge->actions.screen_width||
    (uint32_t)y>=bridge->actions.screen_height)return 0;
 if(nusantara_arm64_desktop_start_menu_hit_test_v1(bridge->actions.screen_width,
    bridge->actions.screen_height,1,x,y,&selected)==NUSANTARA_ARM64_START_MENU_OK){
  bridge->last_dispatch_status=(int)nusantara_arm64_fm_start_menu_launch_dispatch_v1(bridge,x,y,&selected);
  return 1;
 }
 {
  uint32_t panel_width=bridge->actions.screen_width<NUSANTARA_ARM64_DESKTOP_START_MENU_WIDTH?
   bridge->actions.screen_width:NUSANTARA_ARM64_DESKTOP_START_MENU_WIDTH;
  uint32_t panel_height=bridge->actions.screen_height>NUSANTARA_ARM64_DESKTOP_START_MENU_HEIGHT+40u?
   NUSANTARA_ARM64_DESKTOP_START_MENU_HEIGHT:(bridge->actions.screen_height>40u?
   bridge->actions.screen_height-40u:bridge->actions.screen_height);
  uint32_t panel_left=bridge->actions.screen_width>panel_width?8u:0u;
  uint32_t panel_top=bridge->actions.screen_height>40u+panel_height?
   bridge->actions.screen_height-40u-panel_height:0u;
  if((uint32_t)x>=panel_left&&(uint32_t)x<panel_left+panel_width&&
     (uint32_t)y>=panel_top&&(uint32_t)y<panel_top+panel_height)return 1;
 }
 (void)nusantara_arm64_fm_start_menu_launch_set_open_v1(bridge,0);
 return 0;
}
static int terima_tombol(uint32_t key,uint32_t modifiers,void *context){
 nusantara_arm64_fm_start_menu_launch_v1_t *bridge=(nusantara_arm64_fm_start_menu_launch_v1_t *)context;
 (void)modifiers;
 if(!bridge||!bridge->actions.is_open||key!=NUSANTARA_ARM64_KEY_ESCAPE)return 0;
 (void)nusantara_arm64_fm_start_menu_launch_set_open_v1(bridge,0);
 return 1;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_attach_input_v1(nusantara_arm64_fm_start_menu_launch_v1_t *bridge,
 nusantara_arm64_desktop_input_router_v1_t *router){
 if(!bridge||!router)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 if(nusantara_arm64_desktop_input_set_pointer_up_handler_v1(router,terima_klik_atas,bridge)!=NUSANTARA_ARM64_DESKTOP_INPUT_OK||
    nusantara_arm64_desktop_input_set_key_down_handler_v1(router,terima_tombol,bridge)!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)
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
