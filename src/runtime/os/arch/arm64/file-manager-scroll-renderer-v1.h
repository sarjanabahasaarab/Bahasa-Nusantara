/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_SCROLL_RENDERER_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_SCROLL_RENDERER_V1_H
#include "desktop-shell-scene-v1.h"
#include "file-manager-scroll-v1.h"
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_scrollbar_scene_build_v1(
 const nusantara_arm64_fm_scroll_state_t *scroll,uint32_t window_width,
 uint32_t content_height,nusantara_arm64_desktop_draw_command_t *commands,
 size_t capacity,size_t *out_count);
#endif
