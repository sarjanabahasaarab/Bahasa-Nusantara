/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_GRID_VIEW_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_GRID_VIEW_V1_H
#include "desktop-shell-scene-v1.h"
#include "file-manager-grid-v1.h"
#include "file-manager-interaction-v1.h"
/* Builds the dynamic File Manager item layer in window-local coordinates.
 * The caller appends it after the sidebar/toolbar scene. */
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_grid_scene_build_v1(
 uint32_t window_width,uint32_t content_height,
 const nusantara_arm64_fm_controller_t *controller,
 const nusantara_arm64_fm_interaction_t *interaction,
 size_t first_item,nusantara_arm64_desktop_draw_command_t *commands,
 size_t capacity,size_t *out_count);
#endif
