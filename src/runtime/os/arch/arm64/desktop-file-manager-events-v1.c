/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-file-manager-events-v1.h"
#include "file-manager-window-geometry-v1.h"
static char hid_ascii(uint32_t code,uint32_t modifiers) {
 static const char letters[]="abcdefghijklmnopqrstuvwxyz";
 static const char digits[]="1234567890";
 if(code>=0x04u&&code<=0x1du) {
  char c=letters[code-0x04u];
  return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?(char)(c-'a'+'A'):c;
 }
 if(code>=0x1eu&&code<=0x27u) {
  char c=digits[code-0x1eu];
  if(modifiers&NUSANTARA_ARM64_MOD_SHIFT) {
   static const char shifted[]="!@#$%^&*()";
   return shifted[code-0x1eu];
  }
  return c;
 }
 if(code==0x2cu)return ' ';
 if(code==0x2du)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'_':'-';
 if(code==0x2eu)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'+':'=';
 if(code==0x2fu)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'{':'[';
 if(code==0x30u)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'}':']';
 if(code==0x31u)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'|':'\\';
 if(code==0x33u)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?':':';';
 if(code==0x34u)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'"':'\'';
 if(code==0x36u)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'<':',';
 if(code==0x37u)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'>':'.';
 if(code==0x38u)return (modifiers&NUSANTARA_ARM64_MOD_SHIFT)?'?':'/';
 return 0;
}
nusantara_arm64_desktop_fm_route_status_t
nusantara_arm64_desktop_file_manager_route_event_v1(
 nusantara_arm64_desktop_input_router_v1_t *router,
 nusantara_arm64_window_manager_v1_t *wm,
 nusantara_arm64_fm_event_bridge_t *fm,
 const nusantara_arm64_desktop_input_event_v1_t *event,
 nusantara_arm64_desktop_fm_route_result_t *out) {
 nusantara_arm64_desktop_input_status_t ds;
 const nusantara_arm64_window_v1_t *active;
 nusantara_arm64_fm_window_viewport_v1_t viewport;
 nusantara_arm64_fm_geometry_status_t gs;
 int32_t local_x=0,local_y=0;
 uint32_t content_height;
 nusantara_arm64_fm_bridge_event_t fe;
 nusantara_arm64_fm_bridge_status_t fs;
 if(!router||!wm||!fm||!event||!out)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_INVALID_ARGUMENT;
 out->delivered_to_file_manager=0;out->file_manager_result=NUSANTARA_ARM64_FM_BRIDGE_IGNORED;
 ds=nusantara_arm64_desktop_input_enqueue_v1(router,event);
 if(ds!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_DESKTOP_ERROR;
 ds=nusantara_arm64_desktop_input_process_one_v1(router,wm);
 if(ds!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_DESKTOP_ERROR;
 if(wm->active_id==0u)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
 active=nusantara_arm64_window_get_v1(wm,wm->active_id);
 if(!active||active->app_id!=NUSANTARA_ARM64_APP_FILES||
    active->state==NUSANTARA_ARM64_WINDOW_MINIMIZED)
  return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
 /* Window decorations occupy the top 32 pixels; File Manager receives
  * coordinates relative to the remaining client/content rectangle. */
 if(active->width<640u||active->height<=32u||active->height-32u<480u)
  return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
 content_height=active->height-32u;
 viewport.window=(nusantara_arm64_fm_rect_v1_t){active->x,active->y,active->width,active->height};
 viewport.inset_left=0u;viewport.inset_top=32u;
 viewport.inset_right=0u;viewport.inset_bottom=0u;
 if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP) {
  gs=nusantara_arm64_fm_window_map_pointer_v1(&viewport,event->x,event->y,&local_x,&local_y);
  if(gs==NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT)
   return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  if(gs!=NUSANTARA_ARM64_FM_GEOMETRY_OK)
   return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_INVALID_ARGUMENT;
 }
 if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP&&
    event->code==NUSANTARA_ARM64_POINTER_BUTTON_LEFT) {
  fe=(nusantara_arm64_fm_bridge_event_t){NUSANTARA_ARM64_FM_BRIDGE_POINTER_RELEASE,
     local_x,local_y,0,(event->modifiers&NUSANTARA_ARM64_MOD_SHIFT)!=0u};
 } else if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN) {
  if(event->code==NUSANTARA_ARM64_KEY_ESCAPE)
   fe=(nusantara_arm64_fm_bridge_event_t){NUSANTARA_ARM64_FM_BRIDGE_ESCAPE,0,0,0,0};
  else if(event->code==0x28u)
   fe=(nusantara_arm64_fm_bridge_event_t){NUSANTARA_ARM64_FM_BRIDGE_ENTER,0,0,0,0};
  else if(event->code==0x2au)
   fe=(nusantara_arm64_fm_bridge_event_t){NUSANTARA_ARM64_FM_BRIDGE_BACKSPACE,0,0,0,0};
  else {
   char ch=hid_ascii(event->code,event->modifiers);
   if(ch==0)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
   fe=(nusantara_arm64_fm_bridge_event_t){NUSANTARA_ARM64_FM_BRIDGE_CHARACTER,0,0,ch,0};
  }
 } else return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
 fs=nusantara_arm64_fm_event_bridge_dispatch_v1(fm,active->width,content_height,&fe,&out->file_manager_result);
 if(fs!=NUSANTARA_ARM64_FM_BRIDGE_OK)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_FILE_MANAGER_ERROR;
 out->delivered_to_file_manager=1;
 return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
}
