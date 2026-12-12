/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-start-menu-actions-v1.h"
#include <assert.h>
static uint32_t last_app;static int should_fail;
static int record_action(nusantara_arm64_start_menu_app_t app,void *ctx){(void)ctx;last_app=(uint32_t)app;return !should_fail;}
int main(void){
 nusantara_arm64_start_menu_actions_v1_t actions;nusantara_arm64_start_menu_app_t selected;
 assert(nusantara_arm64_desktop_start_menu_actions_init_v1(&actions,1024u,768u,record_action,0)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_desktop_start_menu_actions_dispatch_v1(&actions,30,450,&selected)==NUSANTARA_ARM64_START_MENU_NOT_FOUND);
 assert(nusantara_arm64_desktop_start_menu_actions_set_open_v1(&actions,1)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_desktop_start_menu_actions_dispatch_v1(&actions,30,450,&selected)==NUSANTARA_ARM64_START_MENU_OK);
 assert(selected==NUSANTARA_ARM64_START_MENU_APP_FILES&&last_app==NUSANTARA_ARM64_START_MENU_APP_FILES);
 assert(actions.dispatched==1u&&!actions.is_open);
 assert(nusantara_arm64_desktop_start_menu_actions_set_open_v1(&actions,1)==NUSANTARA_ARM64_START_MENU_OK);
 should_fail=1;
 assert(nusantara_arm64_desktop_start_menu_actions_dispatch_v1(&actions,220,450,&selected)==NUSANTARA_ARM64_START_MENU_WINDOW_ERROR);
 assert(actions.failed==1u&&actions.is_open);
 should_fail=0;
 assert(nusantara_arm64_desktop_start_menu_actions_dispatch_v1(&actions,1000,700,&selected)==NUSANTARA_ARM64_START_MENU_NOT_FOUND);
 return 0;
}
