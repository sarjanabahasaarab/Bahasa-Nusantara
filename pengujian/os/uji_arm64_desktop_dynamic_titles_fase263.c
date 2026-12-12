/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-window-renderer-v1.h"
#include "desktop-taskbar-v1.h"

static size_t hitung_teks_putih(
 const nusantara_arm64_desktop_draw_command_t *draw,size_t count,
 int32_t min_x,int32_t max_x,int32_t min_y,int32_t max_y)
{
 size_t i,n=0u;
 for(i=0u;i<count;i++)
  if(draw[i].red==245u&&draw[i].green==248u&&draw[i].blue==252u&&
     draw[i].x>=min_x&&draw[i].x<max_x&&draw[i].y>=min_y&&draw[i].y<max_y)
   ++n;
 return n;
}

int main(void)
{
 nusantara_arm64_window_manager_v1_t wm;
 nusantara_arm64_window_config_v1_t cfg={80,100,720u,460u,320u,220u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_draw_command_t draw[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];
 nusantara_arm64_desktop_draw_command_t bar[NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS];
 const nusantara_arm64_window_v1_t *window;
 size_t count=0u,bar_count=0u;
 uint32_t id=0u;
 assert(nusantara_arm64_window_manager_init_v1(&wm,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&wm,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 wm.windows[0].app_id=NUSANTARA_ARM64_APP_FILES;
 assert(nusantara_arm64_window_set_title_v1(&wm,id,"DOKUMEN BARU")==NUSANTARA_ARM64_WINDOW_OK);
 window=nusantara_arm64_window_get_v1(&wm,id);
 assert(window!=0&&window->title[0]=='D'&&window->title[12]=='\0');
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&wm,0u,draw,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(hitung_teks_putih(draw,count,88,210,108,124)>0u);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&wm,0u,bar,
  NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&bar_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(hitung_teks_putih(bar,bar_count,60,148,bar_count?576:576,600)>0u);
 assert(nusantara_arm64_window_set_title_v1(&wm,id,"12345678901234567")==NUSANTARA_ARM64_WINDOW_TITLE_TOO_LONG);
 assert(nusantara_arm64_window_set_title_v1(&wm,id,"BARIS\nBARU")==NUSANTARA_ARM64_WINDOW_INVALID_TITLE);
 assert(nusantara_arm64_window_set_title_v1(&wm,id,0)==NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT);
 window=nusantara_arm64_window_get_v1(&wm,id);
 assert(window!=0&&window->title[0]=='D');
 assert(nusantara_arm64_window_set_title_v1(&wm,id,"")==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_v1(&wm,id)->title[0]=='\0');
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&wm,0u,draw,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(hitung_teks_putih(draw,count,88,150,108,124)>0u);
 assert(nusantara_arm64_window_set_title_v1(&wm,999u,"TIDAK ADA")==NUSANTARA_ARM64_WINDOW_NOT_FOUND);
 return 0;
}
