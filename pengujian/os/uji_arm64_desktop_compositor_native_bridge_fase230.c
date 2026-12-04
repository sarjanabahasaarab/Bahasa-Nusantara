/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "desktop-compositor-native-bridge.h"

int main(void)
{
    uint8_t pixels[4u * 3u * 4u];
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x910000), sizeof(pixels), 4u, 3u, 16u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_arm64_framebuffer_window_mapping_t mapping;
    nusantara_arm64_native_framebuffer_surface_t surface;
    nusantara_arm64_desktop_bridge_result_t result;
    nusantara_arm64_desktop_draw_command_t commands[2] = {
        { NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT, 1, 1, 2u, 1u, 0x10, 0x20, 0x30, 0x40 },
        { NUSANTARA_ARM64_DESKTOP_COMMAND_PIXEL, 0, 0, 0u, 0u, 0xaa, 0xbb, 0xcc, 0xdd }
    };

    memset(pixels, 0, sizeof(pixels));
    memset(&mapping, 0, sizeof(mapping));
    mapping.active = 1;
    mapping.mapping.pixel_virtual = (uint64_t)(uintptr_t)pixels;
    mapping.mapping.physical_base = fb.physical_base;
    mapping.mapping.byte_length = fb.byte_length;
    mapping.mapping.mapped_length = fb.byte_length;
    mapping.mapping.mapped_pages = 1u;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);

    assert(nusantara_arm64_desktop_compositor_execute(&surface, commands, 2u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_OK);
    assert(result.commands_processed == 2u);
    assert(result.pixels_written == 3u);
    /* X8R8G8B8 is stored as B,G,R,255. */
    assert(pixels[(1u * 4u + 1u) * 4u] == 0x30u);
    assert(pixels[(1u * 4u + 1u) * 4u + 1u] == 0x20u);
    assert(pixels[(1u * 4u + 1u) * 4u + 2u] == 0x10u);
    assert(pixels[0] == 0xccu && pixels[1] == 0xbbu && pixels[2] == 0xaau);

    assert(nusantara_arm64_desktop_compositor_execute(&surface, 0, 0u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_OK);
    assert(result.commands_processed == 0u && result.pixels_written == 0u);
    assert(nusantara_arm64_desktop_compositor_execute(&surface, 0, 1u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT);

    commands[0].kind = 99u;
    assert(nusantara_arm64_desktop_compositor_execute(&surface, commands, 1u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_COMMAND);
    assert(result.commands_processed == 0u);
    commands[0].kind = NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT;
    commands[0].width = 0u;
    assert(nusantara_arm64_desktop_compositor_execute(&surface, commands, 1u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_COMMAND);
    commands[0].kind = NUSANTARA_ARM64_DESKTOP_COMMAND_PIXEL;
    commands[0].x = 4;
    commands[0].y = 0;
    assert(nusantara_arm64_desktop_compositor_execute(&surface, commands, 1u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_SURFACE_ERROR);
    assert(result.surface_status == NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR);
    assert(result.commands_processed == 0u);
    assert(nusantara_arm64_desktop_compositor_execute(&surface, commands, NUSANTARA_ARM64_DESKTOP_BRIDGE_MAX_COMMANDS + 1u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_TOO_MANY_COMMANDS);
    assert(nusantara_arm64_desktop_compositor_execute(&surface, commands, 1u, 0) == NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT);
    return 0;
}
