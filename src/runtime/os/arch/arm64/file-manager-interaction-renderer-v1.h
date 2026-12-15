/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_INTERACTION_RENDERER_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_INTERACTION_RENDERER_V1_H
#include "desktop-shell-scene-v1.h"
#include "file-manager-interaction-v1.h"
/* Builds UI overlays in File Manager window-local coordinates. Append these
 * commands after the base File Manager scene and before presenting the frame. */
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_interaction_scene_build_v1(
 uint32_t screen_width,uint32_t screen_height,
 const nusantara_arm64_fm_interaction_t *interaction,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *out_count);
#endif
