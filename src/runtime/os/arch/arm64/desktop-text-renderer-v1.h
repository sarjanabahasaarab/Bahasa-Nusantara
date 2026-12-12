/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_TEXT_RENDERER_V1_H
#define NUSANTARA_ARM64_DESKTOP_TEXT_RENDERER_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-compositor-native-bridge.h"
#define NUSANTARA_ARM64_DESKTOP_TEXT_MAX_CHARS 64u
#define NUSANTARA_ARM64_DESKTOP_TEXT_MAX_COMMANDS (NUSANTARA_ARM64_DESKTOP_TEXT_MAX_CHARS * 21u)
#define NUSANTARA_ARM64_DESKTOP_TEXT_GLYPH_WIDTH 5u
#define NUSANTARA_ARM64_DESKTOP_TEXT_GLYPH_HEIGHT 7u
#define NUSANTARA_ARM64_DESKTOP_TEXT_ADVANCE 6u
typedef enum nusantara_arm64_text_status {
 NUSANTARA_ARM64_TEXT_OK=0,
 NUSANTARA_ARM64_TEXT_INVALID_ARGUMENT,
 NUSANTARA_ARM64_TEXT_BUFFER_TOO_SMALL,
 NUSANTARA_ARM64_TEXT_TOO_LONG,
 NUSANTARA_ARM64_TEXT_INVALID_SCALE,
 NUSANTARA_ARM64_TEXT_COORDINATE_OVERFLOW
} nusantara_arm64_text_status_t;
/* Renders bounded ASCII text as native fill-rectangle runs; no allocation. */
nusantara_arm64_text_status_t
nusantara_arm64_desktop_text_build_v1(
 const char *text,int32_t x,int32_t y,uint32_t scale,
 uint8_t red,uint8_t green,uint8_t blue,uint8_t alpha,
 nusantara_arm64_desktop_draw_command_t *commands,size_t capacity,
 size_t *out_count);
#endif
