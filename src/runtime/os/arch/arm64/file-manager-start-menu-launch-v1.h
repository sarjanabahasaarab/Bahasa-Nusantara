/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_START_MENU_LAUNCH_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_START_MENU_LAUNCH_V1_H
#include "desktop-start-menu-actions-v1.h"
#include "file-manager-app-lifecycle-v1.h"
#include "desktop-input-router-v1.h"
#include "desktop-taskbar-v1.h"
typedef struct nusantara_arm64_fm_start_menu_launch_v1 {
 nusantara_arm64_start_menu_actions_v1_t actions;
 nusantara_arm64_fm_app_lifecycle_v1_t *lifecycle;
 nusantara_arm64_window_manager_v1_t *windows;
 nusantara_arm64_fm_renderer_mount_v1_t *renderer;
 nusantara_arm64_fm_boot_state_t *boot;
 nusantara_arm64_fm_store_t *store;
 nusantara_arm64_fm_controller_t *controller;
 nusantara_arm64_fm_interaction_t *interaction;
 nusantara_arm64_fm_scroll_state_t *scroll;
 uint32_t workspace,last_window_id,last_taskbar_window_id;
 nusantara_arm64_desktop_taskbar_scroll_v1_t taskbar_scroll;
 int32_t taskbar_touch_y;
 uint32_t taskbar_touch_active;
 uint64_t files_launches,other_launches,launch_failures;
 uint64_t taskbar_activations,taskbar_failures;
 int last_dispatch_status;
} nusantara_arm64_fm_start_menu_launch_v1_t;
/* Installs the concrete Files lifecycle callback behind the Start Menu action bridge. */
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_init_v1(nusantara_arm64_fm_start_menu_launch_v1_t *,
 uint32_t,uint32_t,uint32_t,nusantara_arm64_fm_app_lifecycle_v1_t *,
 nusantara_arm64_window_manager_v1_t *,nusantara_arm64_fm_renderer_mount_v1_t *,
 nusantara_arm64_fm_boot_state_t *,nusantara_arm64_fm_store_t *,
 nusantara_arm64_fm_controller_t *,nusantara_arm64_fm_interaction_t *,
 nusantara_arm64_fm_scroll_state_t *);
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_set_open_v1(nusantara_arm64_fm_start_menu_launch_v1_t *,int);
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_taskbar_hit_test_v1(uint32_t,uint32_t,int32_t,int32_t,int *);
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_attach_input_v1(nusantara_arm64_fm_start_menu_launch_v1_t *,nusantara_arm64_desktop_input_router_v1_t *);
nusantara_arm64_start_menu_status_t
nusantara_arm64_fm_start_menu_launch_dispatch_v1(nusantara_arm64_fm_start_menu_launch_v1_t *,int32_t,int32_t,nusantara_arm64_start_menu_app_t *);
#endif
