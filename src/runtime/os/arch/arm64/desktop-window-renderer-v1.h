/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_V1_H
#define NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-session-v1.h"
#include "desktop-window-manager-v1.h"
#include "file-manager-compositor-v1.h"
#define NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_LABEL_MAX_COMMANDS (NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_MAX_CHARS * 21u)
#define NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_FILE_MANAGER_COMMANDS 2048u
#define NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS (NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY * (7u + NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_LABEL_MAX_COMMANDS + NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_FILE_MANAGER_COMMANDS))
typedef enum nusantara_arm64_window_renderer_status {
 NUSANTARA_ARM64_WINDOW_RENDERER_OK = 0,
 NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT,
 NUSANTARA_ARM64_WINDOW_RENDERER_BUFFER_TOO_SMALL,
 NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_GEOMETRY
} nusantara_arm64_window_renderer_status_t;
/* Bind live File Manager model state to the window renderer. Pass NULL for all
 * three pointers to detach it. State objects must outlive render calls. */
nusantara_arm64_window_renderer_status_t
nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(
 nusantara_arm64_fm_controller_t *controller,
 nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_fm_scroll_state_t *scroll);
nusantara_arm64_window_renderer_status_t
nusantara_arm64_desktop_window_renderer_build_v1(
 const nusantara_arm64_window_manager_v1_t *manager, uint32_t workspace,
 nusantara_arm64_desktop_draw_command_t *commands, size_t command_capacity,
 size_t *out_command_count);
nusantara_arm64_desktop_session_status_t
nusantara_arm64_desktop_window_renderer_render_v1(
 nusantara_arm64_desktop_session_v1_t *session,
 const nusantara_arm64_fdt_framebuffer_t *framebuffer,
 const nusantara_arm64_framebuffer_window_mapping_t *mapping,
 const nusantara_arm64_window_manager_v1_t *manager, uint32_t workspace,
 nusantara_arm64_desktop_bridge_result_t *result);
#endif
