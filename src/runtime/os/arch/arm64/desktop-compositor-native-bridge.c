/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-compositor-native-bridge.h"
#include <stddef.h>
#include <stdint.h>
#include <stdint.h>
#include <stddef.h>

nusantara_arm64_desktop_bridge_status_t
nusantara_arm64_desktop_compositor_execute(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    const nusantara_arm64_desktop_draw_command_t *commands,
    size_t command_count,
    nusantara_arm64_desktop_bridge_result_t *result)
{
    size_t i;
    if (result != 0) {
        result->commands_processed = 0u;
        result->pixels_written = 0u;
        result->surface_status = NUSANTARA_ARM64_NATIVE_SURFACE_OK;
    }
    if (surface == 0 || result == 0 || (command_count != 0u && commands == 0))
        return NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT;
    if (command_count > NUSANTARA_ARM64_DESKTOP_BRIDGE_MAX_COMMANDS)
        return NUSANTARA_ARM64_DESKTOP_BRIDGE_TOO_MANY_COMMANDS;

    for (i = 0u; i < command_count; ++i) {
        const nusantara_arm64_desktop_draw_command_t *command = &commands[i];
        nusantara_arm64_native_surface_status_t status;
        size_t written = 0u;
        if (command->kind == NUSANTARA_ARM64_DESKTOP_COMMAND_PIXEL) {
            if (command->x < 0 || command->y < 0)
                return NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_COMMAND;
            status = nusantara_arm64_native_framebuffer_put_pixel(
                surface, (uint32_t)command->x, (uint32_t)command->y,
                command->red, command->green, command->blue, command->alpha);
            written = status == NUSANTARA_ARM64_NATIVE_SURFACE_OK ? 1u : 0u;
        } else if (command->kind == NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT) {
            if (command->width == 0u || command->height == 0u)
                return NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_COMMAND;
            status = nusantara_arm64_native_framebuffer_fill_rect(
                surface, command->x, command->y, command->width, command->height,
                command->red, command->green, command->blue, command->alpha,
                &written);
        } else {
            return NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_COMMAND;
        }
        if (status != NUSANTARA_ARM64_NATIVE_SURFACE_OK) {
            result->surface_status = status;
            return NUSANTARA_ARM64_DESKTOP_BRIDGE_SURFACE_ERROR;
        }
        if (written > SIZE_MAX - result->pixels_written)
            return NUSANTARA_ARM64_DESKTOP_BRIDGE_COUNTER_OVERFLOW;
        result->pixels_written += written;
        result->commands_processed++;
    }
    return NUSANTARA_ARM64_DESKTOP_BRIDGE_OK;
}
