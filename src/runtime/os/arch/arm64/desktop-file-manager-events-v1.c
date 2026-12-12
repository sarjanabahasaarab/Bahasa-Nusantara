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
 if(!router||!wm||!fm||!fm->interaction||!fm->interaction->controller||!event||!out)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_INVALID_ARGUMENT;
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
 if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP||
    event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN||
    event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE||
    event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_WHEEL||
    event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_START||
    event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_MOVE||
    event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_END) {
  gs=nusantara_arm64_fm_window_map_pointer_v1(&viewport,event->x,event->y,&local_x,&local_y);
  if(gs==NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT) {
   if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP)fm->scrollbar_dragging=0;
   return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
  if(gs!=NUSANTARA_ARM64_FM_GEOMETRY_OK)
   return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_INVALID_ARGUMENT;
 }
 {
  uint32_t grid_w=active->width>212u?active->width-212u:0u;
  uint32_t grid_h=content_height>138u?content_height-138u:0u;
  uint32_t track_h=content_height>154u?content_height-154u:0u;
  if(nusantara_arm64_fm_scroll_sync_v1(&fm->scroll,grid_w,grid_h,
       fm->interaction->controller->item_count)!=NUSANTARA_ARM64_FM_SCROLL_OK)
   return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_FILE_MANAGER_ERROR;
  fm->scroll_initialized=1;
  if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_WHEEL) {
   int32_t delta=(int32_t)event->code;
   if(delta!=0) (void)nusantara_arm64_fm_scroll_apply_v1(&fm->scroll,
     delta>0?NUSANTARA_ARM64_FM_SCROLL_LINE_DOWN:NUSANTARA_ARM64_FM_SCROLL_LINE_UP);
   out->delivered_to_file_manager=1;return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
  if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_START) {
   fm->touch_active=1;fm->touch_last_y=local_y;
   out->delivered_to_file_manager=1;return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
  if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_MOVE&&fm->touch_active) {
   int32_t delta=local_y-fm->touch_last_y;
   while(delta<=-120) {
    (void)nusantara_arm64_fm_scroll_apply_v1(&fm->scroll,NUSANTARA_ARM64_FM_SCROLL_LINE_DOWN);
    fm->touch_last_y-=120;delta+=120;
   }
   while(delta>=120) {
    (void)nusantara_arm64_fm_scroll_apply_v1(&fm->scroll,NUSANTARA_ARM64_FM_SCROLL_LINE_UP);
    fm->touch_last_y+=120;delta-=120;
   }
   out->delivered_to_file_manager=1;return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
  if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_END) {
   fm->touch_active=0;out->delivered_to_file_manager=1;
   return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
  if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN&&
     event->code==NUSANTARA_ARM64_POINTER_BUTTON_LEFT&&
     local_x>=(int32_t)active->width-24&&local_y>=138&&
     local_y<(int32_t)(138u+track_h)) {
   nusantara_arm64_fm_scrollbar_t bar;
   if(nusantara_arm64_fm_scrollbar_build_v1(&fm->scroll,(int32_t)active->width-18,
       138,track_h,&bar)!=NUSANTARA_ARM64_FM_SCROLL_OK)
    return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_FILE_MANAGER_ERROR;
   if(local_y>=(int32_t)(bar.track_y+bar.thumb_y)&&
      local_y<(int32_t)(bar.track_y+bar.thumb_y+bar.thumb_height)) {
    fm->scrollbar_dragging=1;fm->scrollbar_grab_offset=(uint32_t)local_y-bar.track_y-bar.thumb_y;
   } else {
    (void)nusantara_arm64_fm_scroll_apply_v1(&fm->scroll,
      local_y<(int32_t)(bar.track_y+bar.thumb_y)?
      NUSANTARA_ARM64_FM_SCROLL_PAGE_UP:NUSANTARA_ARM64_FM_SCROLL_PAGE_DOWN);
   }
   out->delivered_to_file_manager=1;return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
  if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE&&fm->scrollbar_dragging) {
   (void)nusantara_arm64_fm_scrollbar_drag_v1(&fm->scroll,fm->scrollbar_grab_offset,
       local_y,138,track_h);
   out->delivered_to_file_manager=1;return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
  if(event->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP&&fm->scrollbar_dragging) {
   fm->scrollbar_dragging=0;out->delivered_to_file_manager=1;
   return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
  }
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
 fm->first_item=fm->scroll.first_item;
 fs=nusantara_arm64_fm_event_bridge_dispatch_v1(fm,active->width,content_height,&fe,&out->file_manager_result);
 if(fs!=NUSANTARA_ARM64_FM_BRIDGE_OK)return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_FILE_MANAGER_ERROR;
 out->delivered_to_file_manager=1;
 return NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK;
}
