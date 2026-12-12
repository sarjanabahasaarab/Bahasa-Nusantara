/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_START_MENU_V1_H
#define NUSANTARA_ARM64_DESKTOP_START_MENU_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-window-manager-v1.h"
#include "desktop-compositor-native-bridge.h"
#define NUSANTARA_ARM64_DESKTOP_START_MENU_WIDTH 360u
#define NUSANTARA_ARM64_DESKTOP_START_MENU_HEIGHT 292u
#define NUSANTARA_ARM64_DESKTOP_START_MENU_ITEM_COUNT 5u
#define NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_LABEL_COMMANDS (10u * 21u)
#define NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_COMMANDS (1u + NUSANTARA_ARM64_DESKTOP_START_MENU_ITEM_COUNT * (2u + NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_LABEL_COMMANDS))
typedef enum nusantara_arm64_start_menu_status {
 NUSANTARA_ARM64_START_MENU_OK=0,
 NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT,
 NUSANTARA_ARM64_START_MENU_BUFFER_TOO_SMALL,
 NUSANTARA_ARM64_START_MENU_NOT_FOUND,
 NUSANTARA_ARM64_START_MENU_WINDOW_ERROR
} nusantara_arm64_start_menu_status_t;
typedef enum nusantara_arm64_start_menu_app {
 NUSANTARA_ARM64_START_MENU_APP_FILES=1,
 NUSANTARA_ARM64_START_MENU_APP_BROWSER,
 NUSANTARA_ARM64_START_MENU_APP_EDITOR,
 NUSANTARA_ARM64_START_MENU_APP_TERMINAL,
 NUSANTARA_ARM64_START_MENU_APP_SETTINGS
} nusantara_arm64_start_menu_app_t;
/* Builds the native launcher panel above the bottom taskbar. */
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_build_v1(
 uint32_t screen_width,uint32_t screen_height,int is_open,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count);
/* Resolves a click on a launcher tile to its stable built-in application ID. */
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_hit_test_v1(
 uint32_t screen_width,uint32_t screen_height,int is_open,
 int32_t x,int32_t y,nusantara_arm64_start_menu_app_t *out_app);
/* Opens the selected built-in app, or focuses/restores its existing window. */
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_launch_v1(
 nusantara_arm64_window_manager_v1_t *manager,
 nusantara_arm64_start_menu_app_t app,uint32_t workspace,uint32_t *out_window_id);
#endif
