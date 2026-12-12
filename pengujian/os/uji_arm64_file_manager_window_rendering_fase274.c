/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-start-menu-v1.h"
#include "desktop-window-renderer-v1.h"

static nusantara_arm64_desktop_draw_command_t
 commands[NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS];

int main(void) {
 nusantara_arm64_window_manager_v1_t manager;
 size_t count=0u,i;uint32_t files_id=0u,browser_id=0u;
 uint32_t folder_tile=0u,sidebar=0u,generic_browser=0u;
 assert(nusantara_arm64_window_manager_init_v1(&manager,1280u,800u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&manager,
  NUSANTARA_ARM64_START_MENU_APP_FILES,0u,&files_id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_desktop_start_menu_launch_v1(&manager,
  NUSANTARA_ARM64_START_MENU_APP_BROWSER,0u,&browser_id)==NUSANTARA_ARM64_START_MENU_OK);
 assert(files_id&&browser_id&&files_id!=browser_id);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&manager,0u,
  commands,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==
  NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 assert(count>100u&&count<NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS);
 for(i=0u;i<count;i++) {
  const nusantara_arm64_desktop_draw_command_t *c=&commands[i];
  if(c->red==34u&&c->green==49u&&c->blue==68u&&c->width>100u&&c->height==104u)
   folder_tile=1u;
  if(c->red==25u&&c->green==38u&&c->blue==55u&&c->width==196u)
   sidebar=1u;
  if(c->red==54u&&c->green==145u&&c->blue==220u)
   generic_browser=1u;
 }
 assert(folder_tile&&sidebar&&generic_browser);
 assert(nusantara_arm64_window_minimize_v1(&manager,files_id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_window_renderer_build_v1(&manager,0u,
  commands,NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,&count)==
  NUSANTARA_ARM64_WINDOW_RENDERER_OK);
 for(i=0u;i<count;i++)
  assert(!(commands[i].red==34u&&commands[i].green==49u&&commands[i].blue==68u&&
   commands[i].height==104u));
 return 0;
}
