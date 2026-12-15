/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <string.h>
#include "desktop-start-menu-v1.h"
#include "desktop-window-renderer-v1.h"
static nusantara_arm64_desktop_draw_command_t
 commands[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];
int main(void) {
 nusantara_arm64_window_manager_v1_t manager;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_scroll_state_t scroll={0};
 size_t plain_count=0u,live_count=0u,i;
 uint32_t files_id=0u;int dynamic_folder=0;
 memset(&controller,0,sizeof(controller));
 memset(&interaction,0,sizeof(interaction));
 assert(nusantara_arm64_window_manager_init_v1(&manager,1280u,800u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&manager,
  NUSANTARA_ARM64_START_MENU_APP_FILES,0u,&files_id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(files_id!=0u);
 controller.item_count=1u;
 strcpy(controller.items[0].name,"ARSIP BARU");
 strcpy(controller.items[0].path,"/ARSIP BARU");
 controller.items[0].kind=NUSANTARA_ARM64_FM_DIRECTORY;
 interaction.controller=&controller;
 assert(nusantara_arm64_fm_scroll_sync_v1(&scroll,1068u,642u,1u)==
  NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(NULL,
  &interaction,&scroll)==NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT);
 assert(nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(
  &controller,&interaction,&scroll)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&manager,0u,commands,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&live_count)==
  NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 for(i=0u;i<live_count;i++)
  if(commands[i].red==225u&&commands[i].green==184u&&commands[i].blue==91u&&
     commands[i].width==36u&&commands[i].height==28u)dynamic_folder=1;
 assert(dynamic_folder);
 assert(nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(
  NULL,NULL,NULL)==NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&manager,0u,commands,
  NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&plain_count)==
  NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(plain_count<live_count);
 return 0;
}
