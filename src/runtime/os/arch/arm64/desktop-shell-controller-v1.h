/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_SHELL_CONTROLLER_V1_H
#define NUSANTARA_ARM64_DESKTOP_SHELL_CONTROLLER_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-input-router-v1.h"
#include "desktop-start-menu-v1.h"
#include "desktop-taskbar-v1.h"
#define NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS (NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS + NUSANTARA_ARM64_DESKTOP_START_MENU_MAX_COMMANDS)
#define NUSANTARA_ARM64_DESKTOP_SHELL_LAUNCHER_HIT_WIDTH 48u
typedef struct nusantara_arm64_desktop_shell_controller_v1 {
 uint32_t workspace;
 uint32_t start_menu_open;
 uint64_t pointer_events;
 uint64_t menu_launches;
 uint64_t taskbar_activations;
} nusantara_arm64_desktop_shell_controller_v1_t;
typedef enum nusantara_arm64_desktop_shell_status {
 NUSANTARA_ARM64_DESKTOP_SHELL_OK=0,
 NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT,
 NUSANTARA_ARM64_DESKTOP_SHELL_INPUT_ERROR,
 NUSANTARA_ARM64_DESKTOP_SHELL_RENDER_BUFFER_TOO_SMALL,
 NUSANTARA_ARM64_DESKTOP_SHELL_TASKBAR_ERROR,
 NUSANTARA_ARM64_DESKTOP_SHELL_MENU_ERROR
} nusantara_arm64_desktop_shell_status_t;
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_controller_init_v1(
 nusantara_arm64_desktop_shell_controller_v1_t *controller,uint32_t workspace);
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_dispatch_v1(
 nusantara_arm64_desktop_shell_controller_v1_t *controller,
 nusantara_arm64_desktop_input_router_v1_t *router,
 nusantara_arm64_window_manager_v1_t *manager,
 const nusantara_arm64_desktop_input_event_v1_t *event);
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_build_frame_v1(
 const nusantara_arm64_desktop_shell_controller_v1_t *controller,
 const nusantara_arm64_window_manager_v1_t *manager,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,size_t *out_count);
#endif
