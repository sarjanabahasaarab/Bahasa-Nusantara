/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_DIALOG_RENDERER_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_DIALOG_RENDERER_V1_H
#include "desktop-shell-scene-v1.h"
#include "file-manager-dialogs-v1.h"
/* Builds a modal overlay in File Manager window-local coordinates.
 * The caller appends it after the base scene and translates to window space. */
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_dialog_scene_build_v1(
 uint32_t screen_width,uint32_t screen_height,
 const nusantara_arm64_fm_dialogs_t *dialogs,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *out_count);
#endif
