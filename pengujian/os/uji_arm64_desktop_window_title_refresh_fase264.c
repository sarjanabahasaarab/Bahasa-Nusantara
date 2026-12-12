/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-window-manager-v1.h"
#include "desktop-window-renderer-v1.h"
#include "desktop-taskbar-v1.h"

static size_t teks_putih(const nusantara_arm64_desktop_draw_command_t *v,
 size_t n,int32_t left,int32_t right,int32_t top,int32_t bottom)
{
 size_t i,total=0u;
 for(i=0u;i<n;i++)
  if(v[i].red==245u&&v[i].green==248u&&v[i].blue==252u&&
     v[i].x>=left&&v[i].x<right&&v[i].y>=top&&v[i].y<bottom)++total;
 return total;
}

int main(void)
{
 nusantara_arm64_window_manager_v1_t manager;
 nusantara_arm64_window_config_v1_t cfg={80,100,720u,460u,320u,220u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_draw_command_t window_commands[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];
 nusantara_arm64_desktop_draw_command_t taskbar_commands[NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS];
 const nusantara_arm64_window_v1_t *window;
 size_t window_count=0u,taskbar_count=0u;
 uint32_t id=0u,revision=99u;
 assert(nusantara_arm64_window_manager_init_v1(&manager,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_create_v1(&manager,&cfg,&id)==NUSANTARA_ARM64_WINDOW_OK);
 manager.windows[0].app_id=NUSANTARA_ARM64_APP_EDITOR;
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,&revision)==NUSANTARA_ARM64_WINDOW_OK);
 assert(revision==0u);
 assert(nusantara_arm64_window_set_title_v1(&manager,id,"LAPORAN AWAL")==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,&revision)==NUSANTARA_ARM64_WINDOW_OK);
 assert(revision==1u);
 window=nusantara_arm64_window_get_v1(&manager,id);
 assert(window!=0&&window->id==id&&window->title_revision==1u);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&manager,0u,window_commands,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&window_count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(teks_putih(window_commands,window_count,88,190,108,124)>0u);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&manager,0u,taskbar_commands,
  NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&taskbar_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(teks_putih(taskbar_commands,taskbar_count,60,148,576,600)>0u);

 /* Re-applying the same title does not create a false refresh. */
 assert(nusantara_arm64_window_set_title_v1(&manager,id,"LAPORAN AWAL")==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,&revision)==NUSANTARA_ARM64_WINDOW_OK);
 assert(revision==1u);

 /* Changing the document title updates the same window in place. */
 assert(nusantara_arm64_window_set_title_v1(&manager,id,"LAPORAN AKHIR")==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,&revision)==NUSANTARA_ARM64_WINDOW_OK);
 assert(revision==2u);
 window=nusantara_arm64_window_get_v1(&manager,id);
 assert(window!=0&&window->id==id&&window->title[9]=='A');
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&manager,0u,window_commands,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&window_count)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(teks_putih(window_commands,window_count,88,190,108,124)>0u);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&manager,0u,taskbar_commands,
  NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&taskbar_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(teks_putih(taskbar_commands,taskbar_count,60,148,576,600)>0u);

 assert(nusantara_arm64_window_set_title_v1(&manager,id,"")==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,&revision)==NUSANTARA_ARM64_WINDOW_OK);
 assert(revision==3u);
 assert(nusantara_arm64_window_set_title_v1(&manager,id,"")==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,&revision)==NUSANTARA_ARM64_WINDOW_OK);
 assert(revision==3u);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,999u,&revision)==NUSANTARA_ARM64_WINDOW_NOT_FOUND);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,0)==NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT);
 assert(nusantara_arm64_window_set_title_v1(&manager,id,"JUDUL\nSALAH")==NUSANTARA_ARM64_WINDOW_INVALID_TITLE);
 assert(nusantara_arm64_window_get_title_revision_v1(&manager,id,&revision)==NUSANTARA_ARM64_WINDOW_OK);
 assert(revision==3u);
 return 0;
}
