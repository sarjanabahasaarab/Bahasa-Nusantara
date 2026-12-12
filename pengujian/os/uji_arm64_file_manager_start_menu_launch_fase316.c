/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-start-menu-launch-v1.h"
#include <assert.h>
#include <string.h>
int main(void){
 nusantara_arm64_fm_start_menu_launch_v1_t bridge;
 nusantara_arm64_window_manager_v1_t windows;
 nusantara_arm64_fm_app_lifecycle_v1_t lifecycle;
 nusantara_arm64_start_menu_app_t selected;
 memset(&lifecycle,0,sizeof(lifecycle));
 assert(nusantara_arm64_window_manager_init_v1(&windows,1024u,768u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_fm_start_menu_launch_init_v1(&bridge,1024u,768u,0u,
  &lifecycle,&windows,0,0,0,0,0,0)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_fm_start_menu_launch_dispatch_v1(&bridge,30,450,&selected)==NUSANTARA_ARM64_START_MENU_NOT_FOUND);
 assert(nusantara_arm64_fm_start_menu_launch_set_open_v1(&bridge,1)==NUSANTARA_ARM64_START_MENU_OK);
 /* Files is recognized, but safely rejected until a validated mount is supplied. */
 assert(nusantara_arm64_fm_start_menu_launch_dispatch_v1(&bridge,30,450,&selected)==NUSANTARA_ARM64_START_MENU_WINDOW_ERROR);
 assert(bridge.launch_failures==1u&&bridge.actions.is_open);
 assert(bridge.files_launches==0u&&bridge.last_window_id==0u);
 return 0;
}
