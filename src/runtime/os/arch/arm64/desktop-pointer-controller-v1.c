/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-pointer-controller-v1.h"
#include <limits.h>
#include <stdint.h>
nusantara_arm64_pointer_status_t nusantara_arm64_pointer_controller_init_v1(nusantara_arm64_pointer_controller_v1_t *c,uint32_t workspace) {
 if(!c)return NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT;
 c->workspace=workspace;c->captured_window_id=0u;c->left_down=0u;c->resizing=0u;
 c->drag_offset_x=0;c->drag_offset_y=0;c->pointer_x=0;c->pointer_y=0;
 c->resize_start_x=0;c->resize_start_y=0;c->resize_start_width=0u;c->resize_start_height=0u;
 return NUSANTARA_ARM64_POINTER_OK;
}
static int32_t jepit_i32(int64_t v){if(v<INT32_MIN)return INT32_MIN;if(v>INT32_MAX)return INT32_MAX;return (int32_t)v;}
static uint32_t jepit_ukuran(int64_t v,uint32_t min,uint32_t max){if(v<(int64_t)min)return min;if(v>(int64_t)max)return max;return (uint32_t)v;}
static void lepas(nusantara_arm64_pointer_controller_v1_t *c){c->captured_window_id=0u;c->left_down=0u;c->resizing=0u;}
nusantara_arm64_pointer_status_t nusantara_arm64_pointer_controller_dispatch_v1(nusantara_arm64_pointer_controller_v1_t *c,nusantara_arm64_window_manager_v1_t *m,nusantara_arm64_pointer_event_type_t type,uint32_t button,int32_t x,int32_t y) {
 uint32_t hit=0u;nusantara_arm64_window_status_t ws;
 if(!c||!m)return NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT;
 c->pointer_x=x;c->pointer_y=y;
 if(type==NUSANTARA_ARM64_POINTER_MOVE) {
  if(c->left_down&&c->captured_window_id) {
   if(c->resizing) {
    const nusantara_arm64_window_v1_t *w=nusantara_arm64_window_get_v1(m,c->captured_window_id);uint32_t width,height;
    if(!w||w->state!=NUSANTARA_ARM64_WINDOW_NORMAL||!(w->flags&NUSANTARA_ARM64_WINDOW_RESIZABLE)){lepas(c);return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;}
    width=jepit_ukuran((int64_t)c->resize_start_width+((int64_t)x-c->resize_start_x),w->min_width,w->max_width);
    height=jepit_ukuran((int64_t)c->resize_start_height+((int64_t)y-c->resize_start_y),w->min_height,w->max_height);
    ws=nusantara_arm64_window_resize_v1(m,c->captured_window_id,width,height);
   } else {
    ws=nusantara_arm64_window_move_v1(m,c->captured_window_id,jepit_i32((int64_t)x-c->drag_offset_x),jepit_i32((int64_t)y-c->drag_offset_y));
   }
   if(ws!=NUSANTARA_ARM64_WINDOW_OK){lepas(c);return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;}
  }
  return NUSANTARA_ARM64_POINTER_OK;
 }
 if(type==NUSANTARA_ARM64_POINTER_BUTTON_UP){if(button==NUSANTARA_ARM64_POINTER_BUTTON_LEFT)lepas(c);return NUSANTARA_ARM64_POINTER_OK;}
 if(type!=NUSANTARA_ARM64_POINTER_BUTTON_DOWN)return NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT;
 if(button!=NUSANTARA_ARM64_POINTER_BUTTON_LEFT)return NUSANTARA_ARM64_POINTER_OK;
 c->left_down=1u;c->captured_window_id=0u;c->resizing=0u;
 ws=nusantara_arm64_window_hit_test_v1(m,x,y,c->workspace,&hit);
 if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
 if(hit==0u)return NUSANTARA_ARM64_POINTER_OK;
 ws=nusantara_arm64_window_focus_v1(m,hit);if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
 {
  const nusantara_arm64_window_v1_t *w=nusantara_arm64_window_get_v1(m,hit);int64_t right,bottom,title_bottom;uint32_t title_height;
  if(!w)return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
  right=(int64_t)w->x+w->width;bottom=(int64_t)w->y+w->height;
  title_height=w->height<NUSANTARA_ARM64_POINTER_TITLEBAR_HEIGHT?w->height:NUSANTARA_ARM64_POINTER_TITLEBAR_HEIGHT;
  title_bottom=(int64_t)w->y+title_height;
  if(w->width>=64u&&(int64_t)y>=w->y&&(int64_t)y<title_bottom) {
   const int64_t close_left=right-18;
   const int64_t maximize_left=right-36;
   const int64_t minimize_left=right-54;
   if((int64_t)x>=close_left&&(int64_t)x<right) {
    ws=nusantara_arm64_window_close_v1(m,hit);
    return ws==NUSANTARA_ARM64_WINDOW_OK?NUSANTARA_ARM64_POINTER_OK:NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
   }
   if((int64_t)x>=maximize_left&&(int64_t)x<maximize_left+14) {
    ws=w->state==NUSANTARA_ARM64_WINDOW_MAXIMIZED?
      nusantara_arm64_window_restore_v1(m,hit):nusantara_arm64_window_maximize_v1(m,hit);
    return ws==NUSANTARA_ARM64_WINDOW_OK?NUSANTARA_ARM64_POINTER_OK:NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
   }
   if((int64_t)x>=minimize_left&&(int64_t)x<minimize_left+14) {
    ws=nusantara_arm64_window_minimize_v1(m,hit);
    return ws==NUSANTARA_ARM64_WINDOW_OK?NUSANTARA_ARM64_POINTER_OK:NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
   }
  }
  if(w->state==NUSANTARA_ARM64_WINDOW_NORMAL&&(w->flags&NUSANTARA_ARM64_WINDOW_RESIZABLE)&&
    (int64_t)x>=right-NUSANTARA_ARM64_POINTER_RESIZE_GRIP&&(int64_t)x<right&&
    (int64_t)y>=bottom-NUSANTARA_ARM64_POINTER_RESIZE_GRIP&&(int64_t)y<bottom) {
   c->captured_window_id=hit;c->resizing=1u;c->resize_start_x=x;c->resize_start_y=y;c->resize_start_width=w->width;c->resize_start_height=w->height;
   return NUSANTARA_ARM64_POINTER_OK;
  }
  if(w->state==NUSANTARA_ARM64_WINDOW_NORMAL&&(int64_t)y>=w->y&&(int64_t)y<title_bottom){c->captured_window_id=hit;c->drag_offset_x=x-w->x;c->drag_offset_y=y-w->y;}
 }
 return NUSANTARA_ARM64_POINTER_OK;
}
