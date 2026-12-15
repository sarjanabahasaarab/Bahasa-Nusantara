/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-pointer-controller-v1.h"
#include "desktop-window-renderer-v1.h"

static void klik(nusantara_arm64_pointer_controller_v1_t *p,
                 nusantara_arm64_window_manager_v1_t *m,int32_t x,int32_t y) {
 assert(nusantara_arm64_pointer_controller_dispatch_v1(
  p,m,NUSANTARA_ARM64_POINTER_BUTTON_DOWN,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,x,y)==NUSANTARA_ARM64_POINTER_OK);
 assert(nusantara_arm64_pointer_controller_dispatch_v1(
  p,m,NUSANTARA_ARM64_POINTER_BUTTON_UP,NUSANTARA_ARM64_POINTER_BUTTON_LEFT,x,y)==NUSANTARA_ARM64_POINTER_OK);
}
int main(void) {
 nusantara_arm64_window_manager_v1_t m;
 nusantara_arm64_pointer_controller_v1_t p;
 nusantara_arm64_window_config_v1_t cfg={100,100,300u,200u,120u,80u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_draw_command_t commands[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];
 const nusantara_arm64_window_v1_t *w;uint32_t id=0u;size_t count=0u;
 assert(nusantara_arm64_window_manager_init_v1(&m,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_pointer_controller_init_v1(&p,0u)==NUSANTARA_ARM64_POINTER_OK);
 assert(nusantara_arm64_window_create_v1(&m,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,commands,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(count==7u);
 /* Three visible controls are drawn at the right edge of the title bar. */
 assert(commands[4].x==346&&commands[4].y==105&&commands[4].red==220u);
 assert(commands[5].x==364&&commands[5].y==105&&commands[5].blue==220u);
 assert(commands[6].x==382&&commands[6].y==105&&commands[6].red==220u);
 /* Maximize control toggles back to the saved window geometry. */
 klik(&p,&m,371,112);
 w=nusantara_arm64_window_get_v1(&m,id);assert(w&&w->state==NUSANTARA_ARM64_WINDOW_MAXIMIZED);
 klik(&p,&m,771,12);
 w=nusantara_arm64_window_get_v1(&m,id);assert(w&&w->state==NUSANTARA_ARM64_WINDOW_NORMAL);
 assert(w->x==100&&w->y==100&&w->width==300u&&w->height==200u);
 /* Minimize control changes visibility/state; close control removes the window. */
 klik(&p,&m,353,112);
 w=nusantara_arm64_window_get_v1(&m,id);assert(w&&w->state==NUSANTARA_ARM64_WINDOW_MINIMIZED);
 assert(nusantara_arm64_window_restore_v1(&m,id)==NUSANTARA_ARM64_WINDOW_OK);
 klik(&p,&m,389,112);
 assert(nusantara_arm64_window_get_v1(&m,id)==0);
 assert(m.active_id==0u);
 /* Narrow windows do not draw controls that would overlap their title. */
 cfg.width=60u;cfg.height=120u;cfg.min_width=40u;
 assert(nusantara_arm64_window_create_v1(&m,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,commands,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(count==4u);
 return 0;
}