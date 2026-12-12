/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-start-menu-v1.h"
#include "desktop-taskbar-v1.h"
int main(void) {
 nusantara_arm64_window_manager_v1_t wm;
 nusantara_arm64_window_config_v1_t generic={24,24,720u,420u,320u,220u,0u,0u,0u,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 nusantara_arm64_desktop_draw_command_t commands[NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS];
 size_t count=0u,i;uint32_t generic_id=0u,files_id=0u,browser_id=0u,activated=0u;
 int saw_files=0,saw_browser=0,saw_generic=0;
 assert(nusantara_arm64_window_manager_init_v1(&wm,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 /* A generic 720px window must not be mistaken for the Files application. */
 assert(nusantara_arm64_window_create_v1(&wm,&generic,&generic_id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_window_get_v1(&wm,generic_id)->app_id==NUSANTARA_ARM64_APP_UNKNOWN);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&wm,NUSANTARA_ARM64_START_MENU_APP_FILES,0u,&files_id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(files_id!=generic_id);
 assert(nusantara_arm64_window_get_v1(&wm,files_id)->app_id==NUSANTARA_ARM64_APP_FILES);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&wm,NUSANTARA_ARM64_START_MENU_APP_FILES,0u,&files_id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(wm.active_id==files_id);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&wm,NUSANTARA_ARM64_START_MENU_APP_BROWSER,0u,&browser_id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_window_get_v1(&wm,browser_id)->app_id==NUSANTARA_ARM64_APP_BROWSER);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&wm,0u,commands,
  NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(count>7u);
 for(i=0u;i<count;i++) {
  if(commands[i].red==245u&&commands[i].green==248u&&commands[i].blue==252u) {
   /* All app captions are rasterized as native white glyph runs. */
   if(commands[i].x>=56&&commands[i].x<204)saw_generic=1;
   if(commands[i].x>=208&&commands[i].x<356)saw_files=1;
   if(commands[i].x>=360&&commands[i].x<508)saw_browser=1;
  }
 }
 assert(saw_generic&&saw_files&&saw_browser);
 assert(nusantara_arm64_window_minimize_v1(&wm,files_id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_taskbar_activate_at_v1(&wm,0u,220,580,&activated)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(activated==files_id&&wm.active_id==files_id);
 return 0;
}
