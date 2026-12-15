/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_COMPOSITOR_NATIVE_BRIDGE_H
#define NUSANTARA_ARM64_DESKTOP_COMPOSITOR_NATIVE_BRIDGE_H

#include <stddef.h>
#include <stdint.h>
#include "framebuffer-native-surface.h"

/*
 * Stable, bounded C-side command contract for a platform FFI adapter.
 * This module does not call TypeScript, allocate memory, own the framebuffer
 * mapping, or activate the MMU. The caller must keep the surface mapping live
 * for the entire execution and serialize access to the target framebuffer.
 */
#define NUSANTARA_ARM64_DESKTOP_BRIDGE_MAX_COMMANDS 4096u

typedef enum nusantara_arm64_desktop_command_kind {
    NUSANTARA_ARM64_DESKTOP_COMMAND_PIXEL = 1,
    NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT = 2
} nusantara_arm64_desktop_command_kind_t;

typedef struct nusantara_arm64_desktop_draw_command {
    uint32_t kind;
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t alpha;
} nusantara_arm64_desktop_draw_command_t;

typedef enum nusantara_arm64_desktop_bridge_status {
    NUSANTARA_ARM64_DESKTOP_BRIDGE_OK = 0,
    NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT,
    NUSANTARA_ARM64_DESKTOP_BRIDGE_TOO_MANY_COMMANDS,
    NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_COMMAND,
    NUSANTARA_ARM64_DESKTOP_BRIDGE_SURFACE_ERROR,
    NUSANTARA_ARM64_DESKTOP_BRIDGE_COUNTER_OVERFLOW
} nusantara_arm64_desktop_bridge_status_t;

typedef struct nusantara_arm64_desktop_bridge_result {
    size_t commands_processed;
    size_t pixels_written;
    nusantara_arm64_native_surface_status_t surface_status;
} nusantara_arm64_desktop_bridge_result_t;

/*
 * Execute commands in order. On failure, earlier commands remain applied and
 * commands_processed/pixels_written describe the completed prefix. Pixel
 * coordinates outside the surface and malformed rectangles are rejected by
 * the native surface implementation; no implicit clipping is added here.
 */
nusantara_arm64_desktop_bridge_status_t
nusantara_arm64_desktop_compositor_execute(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    const nusantara_arm64_desktop_draw_command_t *commands,
    size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result);

#endif
