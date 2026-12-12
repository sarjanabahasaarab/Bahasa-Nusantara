/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-window-renderer-v1.h"
int main(void) {
 nusantara_arm64_window_manager_v1_t wm;
 nusantara_arm64_window_config_v1_t generic={20,20,360u,260u,160u,120u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_window_config_v1_t app={80,100,720u,460u,320u,220u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_draw_command_t draw[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];
 size_t count=0u,i;uint32_t generic_id=0u,app_id=0u;int app_caption=0,generic_caption=0;
 assert(nusantara_arm64_window_manager_init_v1(&wm,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&wm,&generic,&generic_id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&wm,&app,&app_id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_v1(&wm,generic_id)->app_id==NUSANTARA_ARM64_APP_UNKNOWN);
 wm.windows[1].app_id=NUSANTARA_ARM64_APP_FILES;
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&wm,0u,draw,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(count>14u);
 for(i=0u;i<count;i++) {
  if(draw[i].red==245u&&draw[i].green==248u&&draw[i].blue==252u) {
   if(draw[i].x>=108&&draw[i].x<160&&draw[i].y>=108&&draw[i].y<116)app_caption=1;
   if(draw[i].x>=28&&draw[i].x<90&&draw[i].y>=28&&draw[i].y<36)generic_caption=1;
  }
 }
 assert(app_caption);
 assert(!generic_caption);
 wm.windows[1].app_id=NUSANTARA_ARM64_APP_SETTINGS;
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&wm,0u,draw,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(count>14u);
 return 0;
}
