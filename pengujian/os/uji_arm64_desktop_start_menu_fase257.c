/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-start-menu-v1.h"
int main(void) {
 nusantara_arm64_desktop_draw_command_t draw[NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_COMMANDS];
 nusantara_arm64_window_manager_v1_t wm;
 size_t count=0u;uint32_t id=0u; nusantara_arm64_start_menu_app_t app;
 assert(nusantara_arm64_desktop_start_menu_build_v1(800u,600u,0,draw,6u,&count)==NUSANTARA_ARM64_START_MENU_OK&&count==0u);
 assert(nusantara_arm64_desktop_start_menu_build_v1(800u,600u,1,draw,
  NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_COMMANDS,&count)==NUSANTARA_ARM64_START_MENU_OK);
 assert(count>6u&&draw[0].x==8&&draw[0].y==268&&draw[0].width==360u);
 assert(nusantara_arm64_desktop_start_menu_build_v1(800u,600u,1,draw,1u,&count)==NUSANTARA_ARM64_START_MENU_BUFFER_TOO_SMALL);
 assert(nusantara_arm64_desktop_start_menu_hit_test_v1(800u,600u,1,20,280,&app)==NUSANTARA_ARM64_START_MENU_OK);
 assert(app==NUSANTARA_ARM64_START_MENU_APP_FILES);
 assert(nusantara_arm64_desktop_start_menu_hit_test_v1(800u,600u,1,700,500,&app)==NUSANTARA_ARM64_START_MENU_NOT_FOUND);
 assert(nusantara_arm64_desktop_start_menu_hit_test_v1(800u,600u,0,20,280,&app)==NUSANTARA_ARM64_START_MENU_NOT_FOUND);
 assert(nusantara_arm64_window_manager_init_v1(&wm,800u,600u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&wm,NUSANTARA_ARM64_START_MENU_APP_FILES,0u,&id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(id!=0u&&wm.active_id==id&&nusantara_arm64_window_get_v1(&wm,id)->width==720u);
 assert(nusantara_arm64_window_get_v1(&wm,id)->app_id==NUSANTARA_ARM64_APP_FILES);
 assert(nusantara_arm64_window_minimize_v1(&wm,id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&wm,NUSANTARA_ARM64_START_MENU_APP_FILES,0u,&id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_window_get_v1(&wm,id)->state==NUSANTARA_ARM64_WINDOW_NORMAL);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&wm,NUSANTARA_ARM64_START_MENU_APP_SETTINGS,0u,&id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_window_get_v1(&wm,id)->width==700u);
 return 0;
}
