/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-compositor-wire-abi-v1.h"
#include <limits.h>
#include <stdint.h>

static uint32_t baca_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static int32_t baca_i32_le(const uint8_t *p)
{
    uint32_t raw = baca_u32_le(p);
    if (raw <= (uint32_t)INT32_MAX)
        return (int32_t)raw;
    return -1 - (int32_t)(UINT32_MAX - raw);
}

nusantara_arm64_desktop_bridge_status_t
nusantara_arm64_desktop_compositor_execute_wire_v1(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    const uint8_t *wire_bytes,
    size_t wire_length,
    size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result)
{
    size_t i;
    if (result == 0 || surface == 0 || (command_count != 0u && wire_bytes == 0))
        return NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT;
    result->commands_processed = 0u;
    result->pixels_written = 0u;
    result->surface_status = NUSANTARA_ARM64_NATIVE_SURFACE_OK;
    if (command_count > NUSANTARA_ARM64_DESKTOP_BRIDGE_MAX_COMMANDS)
        return NUSANTARA_ARM64_DESKTOP_BRIDGE_TOO_MANY_COMMANDS;
    if (command_count > SIZE_MAX / NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE ||
        wire_length != command_count * NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE)
        return NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT;

    for (i = 0u; i < command_count; ++i) {
        const uint8_t *p = wire_bytes + i * NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE;
        nusantara_arm64_desktop_draw_command_t command;
        nusantara_arm64_desktop_bridge_result_t one;
        nusantara_arm64_desktop_bridge_status_t status;
        command.kind = baca_u32_le(p);
        command.x = baca_i32_le(p + 4u);
        command.y = baca_i32_le(p + 8u);
        command.width = baca_u32_le(p + 12u);
        command.height = baca_u32_le(p + 16u);
        command.red = p[20u];
        command.green = p[21u];
        command.blue = p[22u];
        command.alpha = p[23u];
        status = nusantara_arm64_desktop_compositor_execute(surface, &command, 1u, &one);
        if (status != NUSANTARA_ARM64_DESKTOP_BRIDGE_OK) {
            result->surface_status = one.surface_status;
            return status;
        }
        if (one.pixels_written > SIZE_MAX - result->pixels_written)
            return NUSANTARA_ARM64_DESKTOP_BRIDGE_COUNTER_OVERFLOW;
        result->pixels_written += one.pixels_written;
        result->commands_processed++;
    }
    return NUSANTARA_ARM64_DESKTOP_BRIDGE_OK;
}
