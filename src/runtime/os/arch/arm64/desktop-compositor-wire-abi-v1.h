/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_COMPOSITOR_WIRE_ABI_V1_H
#define NUSANTARA_ARM64_DESKTOP_COMPOSITOR_WIRE_ABI_V1_H

#include <stddef.h>
#include <stdint.h>
#include "desktop-compositor-native-bridge.h"

#define NUSANTARA_ARM64_DESKTOP_WIRE_ABI_VERSION 1u
#define NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE 24u

/*
 * Wire record (little-endian, exactly 24 bytes):
 * u32 kind, i32 x, i32 y, u32 width, u32 height, u8 red/green/blue/alpha.
 * This format is independent of C struct padding and pointer width.
 */
nusantara_arm64_desktop_bridge_status_t
nusantara_arm64_desktop_compositor_execute_wire_v1(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    const uint8_t *wire_bytes,
    size_t wire_length,
    size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result);

#endif
