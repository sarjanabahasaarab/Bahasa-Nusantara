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
 (void)nusantara_arm64_desktop_taskbar_scroll_init_v1(&bridge->taskbar_scroll);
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
static int terima_gulir_tugas(const nusantara_arm64_desktop_input_event_v1_t *event,void *context) {
 nusantara_arm64_fm_start_menu_launch_v1_t *bridge=(nusantara_arm64_fm_start_menu_launch_v1_t *)context;
 uint32_t bar_y;int32_t delta=0;
 if(!bridge||!event||!bridge->windows)return 0;
 bar_y=bridge->windows->screen_height>NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT?bridge->windows->screen_height-NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT:0u;
 if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_WHEEL) {
  if(event->y<(int32_t)bar_y||event->y>=(int32_t)bridge->windows->screen_height)return 0;
  delta=event->code?((int32_t)event->code):event->x;
  if(!delta)return 0;
  delta=delta>0?1:-1;
 } else if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_START) {
  if(event->y<(int32_t)bar_y||event->y>=(int32_t)bridge->windows->screen_height)return 0;
  bridge->taskbar_touch_y=event->y;bridge->taskbar_touch_active=1u;return 1;
 } else if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_MOVE) {
  int32_t movement;if(!bridge->taskbar_touch_active)return 0;
  movement=event->y-bridge->taskbar_touch_y;
  if(movement<=-24)delta=1;
  else if(movement>=24)delta=-1;
  if(!delta)return 1;
  bridge->taskbar_touch_y=event->y;
 } else if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_END) {
  bridge->taskbar_touch_active=0u;return 1;
 } else return 0;
 (void)nusantara_arm64_desktop_taskbar_scroll_by_v1(&bridge->taskbar_scroll,bridge->windows,bridge->workspace,delta);
 return 1;
}
static int terima_klik_atas(int32_t x,int32_t y,void *context){
 nusantara_arm64_fm_start_menu_launch_v1_t *bridge=(nusantara_arm64_fm_start_menu_launch_v1_t *)context;
 nusantara_arm64_start_menu_app_t selected;
 int logo_hit=0;
 if(!bridge)return 0;
 {
  int direction=0;
  if(bridge->windows&&nusantara_arm64_desktop_taskbar_scroll_control_hit_test_v1(bridge->windows,&bridge->taskbar_scroll,x,y,&direction)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK) {
   (void)nusantara_arm64_desktop_taskbar_scroll_by_v1(&bridge->taskbar_scroll,bridge->windows,bridge->workspace,direction);
   bridge->last_dispatch_status=NUSANTARA_ARM64_START_MENU_OK;
   return 1;
  }
 }
 if(nusantara_arm64_fm_start_menu_launch_taskbar_hit_test_v1(
    bridge->actions.screen_width,bridge->actions.screen_height,x,y,&logo_hit)==
    NUSANTARA_ARM64_START_MENU_OK&&logo_hit){
  (void)nusantara_arm64_fm_start_menu_launch_set_open_v1(bridge,!bridge->actions.is_open);
  bridge->last_dispatch_status=NUSANTARA_ARM64_START_MENU_OK;
  return 1;
 }
 {
  uint32_t taskbar_window_id=0u;
  nusantara_arm64_desktop_taskbar_status_t taskbar_status=
   nusantara_arm64_desktop_taskbar_activate_scrolled_at_v1(bridge->windows,bridge->workspace,&bridge->taskbar_scroll,
    x,y,&taskbar_window_id);
  if(taskbar_status==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK){
   bridge->last_taskbar_window_id=taskbar_window_id;
   if(bridge->taskbar_activations!=UINT64_MAX)++bridge->taskbar_activations;
   if(bridge->actions.is_open)
    (void)nusantara_arm64_fm_start_menu_launch_set_open_v1(bridge,0);
   bridge->last_dispatch_status=NUSANTARA_ARM64_START_MENU_OK;
   return 1;
  }
  if(taskbar_status!=NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND&&
     bridge->taskbar_failures!=UINT64_MAX)++bridge->taskbar_failures;
 }
 if(!bridge->actions.is_open)return 0;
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
    nusantara_arm64_desktop_input_set_key_down_handler_v1(router,terima_tombol,bridge)!=NUSANTARA_ARM64_DESKTOP_INPUT_OK||
    nusantara_arm64_desktop_input_set_auxiliary_handler_v1(router,terima_gulir_tugas,bridge)!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)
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
