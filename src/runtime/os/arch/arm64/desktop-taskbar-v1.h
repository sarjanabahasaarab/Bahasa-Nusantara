/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_TASKBAR_V1_H
#define NUSANTARA_ARM64_DESKTOP_TASKBAR_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-window-manager-v1.h"
#include "desktop-compositor-native-bridge.h"
#define NUSANTARA_ARM64_DESKTOP_TASKBAR_HEIGHT 40u
#define NUSANTARA_ARM64_DESKTOP_TASKBAR_LAUNCHER_WIDTH 48u
#define NUSANTARA_ARM64_DESKTOP_TASKBAR_LABEL_MAX_COMMANDS (NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_MAX_CHARS * 21u)
#define NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS (4u + NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY * (1u + NUSANTARA_ARM64_DESKTOP_TASKBAR_LABEL_MAX_COMMANDS))
#define NUSANTARA_ARM64_DESKTOP_TASKBAR_ITEM_GAP 4u
typedef enum nusantara_arm64_desktop_taskbar_status {
 NUSANTARA_ARM64_DESKTOP_TASKBAR_OK=0,
 NUSANTARA_ARM64_DESKTOP_TASKBAR_INVALID_ARGUMENT,
 NUSANTARA_ARM64_DESKTOP_TASKBAR_BUFFER_TOO_SMALL,
 NUSANTARA_ARM64_DESKTOP_TASKBAR_WINDOW_ERROR,
 NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND
} nusantara_arm64_desktop_taskbar_status_t;
/* Draws a bottom taskbar and one bounded button per live window in workspace. */
nusantara_arm64_desktop_taskbar_status_t
nusantara_arm64_desktop_taskbar_build_v1(
 const nusantara_arm64_window_manager_v1_t *manager,uint32_t workspace,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count);
/* Activates the taskbar item at screen coordinates, restoring minimized windows. */
nusantara_arm64_desktop_taskbar_status_t
nusantara_arm64_desktop_taskbar_activate_at_v1(
 nusantara_arm64_window_manager_v1_t *manager,uint32_t workspace,
 int32_t x,int32_t y,uint32_t *out_window_id);
#endif
