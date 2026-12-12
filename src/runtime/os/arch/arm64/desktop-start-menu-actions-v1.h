/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_START_MENU_ACTIONS_V1_H
#define NUSANTARA_ARM64_DESKTOP_START_MENU_ACTIONS_V1_H
#include "desktop-start-menu-v1.h"
typedef int (*nusantara_arm64_start_menu_action_fn_v1)(nusantara_arm64_start_menu_app_t,void *);
typedef struct nusantara_arm64_start_menu_actions_v1 {
 uint32_t screen_width,screen_height;
 int is_open;
 uint64_t dispatched,unhandled,failed;
 nusantara_arm64_start_menu_action_fn_v1 action;
 void *context;
} nusantara_arm64_start_menu_actions_v1_t;
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_actions_init_v1(nusantara_arm64_start_menu_actions_v1_t *,uint32_t,uint32_t,nusantara_arm64_start_menu_action_fn_v1,void *);
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_actions_set_open_v1(nusantara_arm64_start_menu_actions_v1_t *,int);
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_actions_dispatch_v1(nusantara_arm64_start_menu_actions_v1_t *,int32_t,int32_t,nusantara_arm64_start_menu_app_t *);
#endif
