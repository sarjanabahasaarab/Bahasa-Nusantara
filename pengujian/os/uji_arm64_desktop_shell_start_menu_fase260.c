/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-shell-controller-v1.h"
static void klik(nusantara_arm64_desktop_shell_controller_v1_t *shell,
 nusantara_arm64_desktop_input_router_v1_t *router,
 nusantara_arm64_window_manager_v1_t *wm,int32_t x,int32_t y) {
 nusantara_arm64_desktop_input_event_v1_t e={NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN,
  NUSANTARA_ARM64_POINTER_BUTTON_LEFT,0u,x,y};
 assert(nusantara_arm64_desktop_shell_dispatch_v1(shell,router,wm,&e)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
}
int main(void) {
 nusantara_arm64_window_manager_v1_t wm;
 nusantara_arm64_desktop_input_router_v1_t router;
 nusantara_arm64_desktop_shell_controller_v1_t shell;
 nusantara_arm64_desktop_draw_command_t frame[NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS];
 nusantara_arm64_window_config_v1_t cfg={100,80,500,360,200,150,0,0,0,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 size_t count=0u,i;uint32_t first=0u;int glyph=0,launcher=0;
 assert(nusantara_arm64_window_manager_init_v1(&wm,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_input_router_init_v1(&router,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_shell_controller_init_v1(&shell,0u)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 assert(nusantara_arm64_window_create_v1(&wm,&cfg,&first)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_shell_build_frame_v1(&shell,&wm,frame,
  NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 for(i=1u;i<4u;i++)if(frame[i].x>=15&&frame[i].x<=22)launcher=1;
 assert(launcher);
 klik(&shell,&router,&wm,20,570);
 assert(shell.start_menu_open==1u);
 assert(nusantara_arm64_desktop_shell_build_frame_v1(&shell,&wm,frame,
  NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_OK);
 assert(count>7u);
 for(i=0u;i<count;i++)if(frame[i].red==245u&&frame[i].green==248u&&frame[i].blue==252u)glyph=1;
 assert(glyph);
 klik(&shell,&router,&wm,20,280);
 assert(shell.start_menu_open==0u&&shell.menu_launches==1u);
 assert(wm.active_id!=first&&nusantara_arm64_window_get_v1(&wm,wm.active_id)!=0);
 klik(&shell,&router,&wm,20,570);
 assert(shell.start_menu_open==1u);
 klik(&shell,&router,&wm,400,200);
 assert(shell.start_menu_open==0u);
 assert(nusantara_arm64_window_minimize_v1(&wm,first)==NUSANTARA_ARM64_WINDOW_OK);
 klik(&shell,&router,&wm,70,570);
 assert(shell.taskbar_activations==1u&&wm.active_id==first);
 assert(nusantara_arm64_window_get_v1(&wm,first)->state==NUSANTARA_ARM64_WINDOW_NORMAL);
 assert(nusantara_arm64_desktop_shell_build_frame_v1(&shell,&wm,frame,1u,&count)==NUSANTARA_ARM64_DESKTOP_SHELL_RENDER_BUFFER_TOO_SMALL);
 return 0;
}
