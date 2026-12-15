/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-start-menu-actions-v1.h"
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_actions_init_v1(nusantara_arm64_start_menu_actions_v1_t *a,uint32_t width,uint32_t height,nusantara_arm64_start_menu_action_fn_v1 action,void *context){
 if(!a||!width||!height||!action)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 a->screen_width=width;a->screen_height=height;a->is_open=0;a->dispatched=0u;a->unhandled=0u;a->failed=0u;a->action=action;a->context=context;
 return NUSANTARA_ARM64_START_MENU_OK;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_actions_set_open_v1(nusantara_arm64_start_menu_actions_v1_t *a,int open){
 if(!a||!a->action)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 a->is_open=open?1:0;return NUSANTARA_ARM64_START_MENU_OK;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_actions_dispatch_v1(nusantara_arm64_start_menu_actions_v1_t *a,int32_t x,int32_t y,nusantara_arm64_start_menu_app_t *out){
 nusantara_arm64_start_menu_app_t app;nusantara_arm64_start_menu_status_t status;
 if(!a||!out||!a->action)return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 *out=(nusantara_arm64_start_menu_app_t)0;
 status=nusantara_arm64_desktop_start_menu_hit_test_v1(a->screen_width,a->screen_height,a->is_open,x,y,&app);
 if(status!=NUSANTARA_ARM64_START_MENU_OK){if(status==NUSANTARA_ARM64_START_MENU_NOT_FOUND&&a->unhandled!=UINT64_MAX)++a->unhandled;return status;}
 if(!a->action(app,a->context)){if(a->failed!=UINT64_MAX)++a->failed;return NUSANTARA_ARM64_START_MENU_WINDOW_ERROR;}
 if(a->dispatched!=UINT64_MAX)++a->dispatched;
 *out=app;a->is_open=0;return NUSANTARA_ARM64_START_MENU_OK;
}
