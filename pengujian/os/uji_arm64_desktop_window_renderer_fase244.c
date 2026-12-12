/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-window-renderer-v1.h"
int main(void) {
 nusantara_arm64_window_manager_v1_t m;
 nusantara_arm64_window_config_v1_t a={40,50,320u,220u,120u,80u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_window_config_v1_t b={80,90,240u,160u,100u,70u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_window_config_v1_t c={120,130,180u,120u,90u,60u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP};
 nusantara_arm64_window_config_v1_t edge={780,580,100u,100u,40u,30u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP};
 nusantara_arm64_desktop_draw_command_t draw[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];
 size_t n=0u;uint32_t aid=0u,bid=0u,cid=0u,eid=0u;
 assert(nusantara_arm64_window_manager_init_v1(&m,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&m,&a,&aid)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&m,&b,&bid)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&m,&c,&cid)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,draw,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&n)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(n==12u&&draw[8].x==122&&draw[8].y==132);
 assert(draw[9].x==120&&draw[9].y==130&&draw[9].red==54u);
 assert(nusantara_arm64_window_focus_v1(&m,aid)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,draw,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&n)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(draw[0].x==82&&draw[4].x==42&&draw[8].x==122);
 assert(draw[5].x==40&&draw[5].red==54u);
 assert(nusantara_arm64_window_minimize_v1(&m,bid)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,draw,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&n)==NUSANTARA_ARM64_WINDOW_RENDERER_OK&&n==8u);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,1u,draw,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&n)==NUSANTARA_ARM64_WINDOW_RENDERER_OK&&n==0u);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,draw,3u,&n)==NUSANTARA_ARM64_WINDOW_RENDERER_BUFFER_TOO_SMALL);
 assert(nusantara_arm64_window_create_v1(&m,&edge,&eid)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,draw,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&n)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(n==12u);
 /* Right/bottom overflow is clipped to the 800x600 framebuffer. */
 assert(draw[8].x==754&&draw[8].y==570&&draw[8].width==46u&&draw[8].height==30u);
 assert(draw[9].x==752&&draw[9].y==568&&draw[9].width==48u&&draw[9].height==32u);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(0,0u,draw,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&n)==NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&m,0u,draw,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,0)==NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT);
 (void)cid;(void)eid;
 return 0;
}
