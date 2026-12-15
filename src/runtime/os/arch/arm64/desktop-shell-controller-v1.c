/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-shell-controller-v1.h"
#include <stdint.h>
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_controller_init_v1(
 nusantara_arm64_desktop_shell_controller_v1_t *c,uint32_t workspace) {
 if(!c)return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 c->workspace=workspace;c->start_menu_open=0u;c->pointer_events=0u;
 c->menu_launches=0u;c->taskbar_activations=0u;
 return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_dispatch_v1(
 nusantara_arm64_desktop_shell_controller_v1_t *c,
 nusantara_arm64_desktop_input_router_v1_t *r,
 nusantara_arm64_window_manager_v1_t *m,
 const nusantara_arm64_desktop_input_event_v1_t *e) {
 nusantara_arm64_desktop_input_status_t input;
 if(!c||!r||!m||!e||c->workspace!=r->keyboard.workspace||
    c->workspace!=r->pointer.workspace)
  return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 if(e->kind==NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN&&
    e->code==NUSANTARA_ARM64_POINTER_BUTTON_LEFT) {
  nusantara_arm64_start_menu_app_t app;
  uint32_t bar_y=m->screen_height>NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT?
   m->screen_height-NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT:0u;
  if(c->start_menu_open) {
   nusantara_arm64_start_menu_status_t hit=
    nusantara_arm64_desktop_start_menu_hit_test_v1(m->screen_width,m->screen_height,1,e->x,e->y,&app);
   if(hit==NUSANTARA_ARM64_START_MENU_OK) {
    uint32_t id=0u;
    if(nusantara_arm64_desktop_start_menu_launch_v1(m,app,c->workspace,&id)!=NUSANTARA_ARM64_START_MENU_OK)
     return NUSANTARA_ARM64_DESKTOP_SHELL_MENU_ERROR;
    c->start_menu_open=0u;if(c->menu_launches!=UINT64_MAX)++c->menu_launches;
    if(c->pointer_events!=UINT64_MAX)++c->pointer_events;
    return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
   }
   c->start_menu_open=0u;
   /* A click outside the menu continues to the underlying desktop control. */
  }
  if(e->x>=0&&e->y>=(int32_t)bar_y&&e->y<(int32_t)m->screen_height&&
     (uint32_t)e->x<NUSANTARA_ARM64_DESKTOP_SHELL_LAUNCHER_HIT_WIDTH) {
   c->start_menu_open=1u;
   if(c->pointer_events!=UINT64_MAX)++c->pointer_events;
   return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
  }
  if(e->y>=(int32_t)bar_y) {
   uint32_t id=0u;
   nusantara_arm64_desktop_taskbar_status_t ts=
    nusantara_arm64_desktop_taskbar_activate_at_v1(m,c->workspace,e->x,e->y,&id);
   if(ts==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK) {
    if(c->taskbar_activations!=UINT64_MAX)++c->taskbar_activations;
    if(c->pointer_events!=UINT64_MAX)++c->pointer_events;
    return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
   }
   if(ts!=NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND)
    return NUSANTARA_ARM64_DESKTOP_SHELL_TASKBAR_ERROR;
  }
 }
 input=nusantara_arm64_desktop_input_enqueue_v1(r,e);
 if(input!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)return NUSANTARA_ARM64_DESKTOP_SHELL_INPUT_ERROR;
 input=nusantara_arm64_desktop_input_process_one_v1(r,m);
 if(input!=NUSANTARA_ARM64_DESKTOP_INPUT_OK)return NUSANTARA_ARM64_DESKTOP_SHELL_INPUT_ERROR;
 if(e->kind<=NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP&&c->pointer_events!=UINT64_MAX)
  ++c->pointer_events;
 return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_build_frame_v1(
 const nusantara_arm64_desktop_shell_controller_v1_t *c,
 const nusantara_arm64_window_manager_v1_t *m,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count) {
 size_t task_count=0u,menu_count=0u;
 nusantara_arm64_desktop_taskbar_status_t ts;
 nusantara_arm64_start_menu_status_t ms;
 if(!c||!m||!out_count||!m->screen_width||!m->screen_height||
    (capacity&&!commands))return NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT;
 *out_count=0u;
 if(capacity<NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS)
  return NUSANTARA_ARM64_DESKTOP_SHELL_RENDER_BUFFER_TOO_SMALL;
 ts=nusantara_arm64_desktop_taskbar_build_v1(m,c->workspace,commands,capacity,&task_count);
 if(ts!=NUSANTARA_ARM64_DESKTOP_TASKBAR_OK)return NUSANTARA_ARM64_DESKTOP_SHELL_TASKBAR_ERROR;
 ms=nusantara_arm64_desktop_start_menu_build_v1(m->screen_width,m->screen_height,
  c->start_menu_open!=0u,commands+task_count,capacity-task_count,&menu_count);
 if(ms!=NUSANTARA_ARM64_START_MENU_OK)return NUSANTARA_ARM64_DESKTOP_SHELL_MENU_ERROR;
 *out_count=task_count+menu_count;
 return NUSANTARA_ARM64_DESKTOP_SHELL_OK;
}
