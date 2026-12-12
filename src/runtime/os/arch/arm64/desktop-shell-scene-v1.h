/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_SHELL_SCENE_V1_H
#define NUSANTARA_ARM64_DESKTOP_SHELL_SCENE_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-compositor-native-bridge.h"
#define NUSANTARA_ARM64_DESKTOP_SHELL_MAX_COMMANDS 1536u
typedef enum nusantara_arm64_desktop_shell_status {
 NUSANTARA_ARM64_DESKTOP_SHELL_OK=0,
 NUSANTARA_ARM64_DESKTOP_SHELL_INVALID_ARGUMENT,
 NUSANTARA_ARM64_DESKTOP_SHELL_BUFFER_TOO_SMALL,
 NUSANTARA_ARM64_DESKTOP_SHELL_TEXT_ERROR
} nusantara_arm64_desktop_shell_status_t;
/* Builds an opaque, framebuffer-friendly hybrid shell: macOS-style top bar
 * and dock, Windows-style Start panel. Blur/alpha compositing is not implied. */
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_desktop_shell_scene_build_v1(
 uint32_t screen_width,uint32_t screen_height,uint32_t start_menu_open,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *out_count);
/* Builds a bounded File Manager window scene. current_path is display text;
 * this renderer does not perform filesystem I/O or mutate files. */
nusantara_arm64_desktop_shell_status_t
nusantara_arm64_file_manager_scene_build_v1(
 uint32_t screen_width,uint32_t screen_height,const char *current_path,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *out_count);
#endif
