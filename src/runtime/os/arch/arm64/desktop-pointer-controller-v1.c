/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-pointer-controller-v1.h"
#include <limits.h>
#include <stdint.h>
nusantara_arm64_pointer_status_t
nusantara_arm64_pointer_controller_init_v1(
 nusantara_arm64_pointer_controller_v1_t *c,uint32_t workspace) {
 if(!c)return NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT;
 c->workspace=workspace;c->captured_window_id=0u;c->left_down=0u;
 c->drag_offset_x=0;c->drag_offset_y=0;c->pointer_x=0;c->pointer_y=0;
 return NUSANTARA_ARM64_POINTER_OK;
}
static int32_t jepit_i32(int64_t value) {
 if(value<INT32_MIN)return INT32_MIN;
 if(value>INT32_MAX)return INT32_MAX;
 return (int32_t)value;
}
nusantara_arm64_pointer_status_t
nusantara_arm64_pointer_controller_dispatch_v1(
 nusantara_arm64_pointer_controller_v1_t *c,
 nusantara_arm64_window_manager_v1_t *m,
 nusantara_arm64_pointer_event_type_t type,uint32_t button,
 int32_t x,int32_t y) {
 uint32_t hit=0u;
 nusantara_arm64_window_status_t ws;
 if(!c||!m)return NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT;
 c->pointer_x=x;c->pointer_y=y;
 if(type==NUSANTARA_ARM64_POINTER_MOVE) {
  if(c->left_down&&c->captured_window_id) {
   const int32_t nx=jepit_i32((int64_t)x-c->drag_offset_x);
   const int32_t ny=jepit_i32((int64_t)y-c->drag_offset_y);
   ws=nusantara_arm64_window_move_v1(m,c->captured_window_id,nx,ny);
   if(ws!=NUSANTARA_ARM64_WINDOW_OK) {
    c->captured_window_id=0u;c->left_down=0u;
    return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
   }
  }
  return NUSANTARA_ARM64_POINTER_OK;
 }
 if(type==NUSANTARA_ARM64_POINTER_BUTTON_UP) {
  if(button==NUSANTARA_ARM64_POINTER_BUTTON_LEFT) {
   c->left_down=0u;c->captured_window_id=0u;
  }
  return NUSANTARA_ARM64_POINTER_OK;
 }
 if(type!=NUSANTARA_ARM64_POINTER_BUTTON_DOWN)
  return NUSANTARA_ARM64_POINTER_INVALID_ARGUMENT;
 if(button!=NUSANTARA_ARM64_POINTER_BUTTON_LEFT)
  return NUSANTARA_ARM64_POINTER_OK;
 c->left_down=1u;c->captured_window_id=0u;
 ws=nusantara_arm64_window_hit_test_v1(m,x,y,c->workspace,&hit);
 if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
 if(hit==0u)return NUSANTARA_ARM64_POINTER_OK;
 ws=nusantara_arm64_window_focus_v1(m,hit);
 if(ws!=NUSANTARA_ARM64_WINDOW_OK)return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
 {
  const nusantara_arm64_window_v1_t *w=nusantara_arm64_window_get_v1(m,hit);
  uint32_t title_height;
  int64_t title_bottom;
  if(!w)return NUSANTARA_ARM64_POINTER_WINDOW_ERROR;
  title_height=w->height<NUSANTARA_ARM64_POINTER_TITLEBAR_HEIGHT?
      w->height:NUSANTARA_ARM64_POINTER_TITLEBAR_HEIGHT;
  title_bottom=(int64_t)w->y+title_height;
  if(w->state==NUSANTARA_ARM64_WINDOW_NORMAL&&
     (int64_t)y>=w->y&&(int64_t)y<title_bottom) {
   c->captured_window_id=hit;
   c->drag_offset_x=x-w->x;c->drag_offset_y=y-w->y;
  }
 }
 return NUSANTARA_ARM64_POINTER_OK;
}
