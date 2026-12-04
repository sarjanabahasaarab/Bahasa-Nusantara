/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "desktop-compositor-wire-abi-v1.h"

int main(void)
{
    uint8_t pixels[4u * 2u * 4u];
    const uint8_t wire[48] = {
        1,0,0,0, 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0xaa,0xbb,0xcc,0xdd,
        2,0,0,0, 1,0,0,0, 0,0,0,0, 2,0,0,0, 1,0,0,0, 0x10,0x20,0x30,0x40
    };
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x920000), sizeof(pixels), 4u, 2u, 16u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_arm64_framebuffer_window_mapping_t mapping;
    nusantara_arm64_native_framebuffer_surface_t surface;
    nusantara_arm64_desktop_bridge_result_t result;

    memset(pixels, 0, sizeof(pixels));
    memset(&mapping, 0, sizeof(mapping));
    mapping.active = 1;
    mapping.mapping.pixel_virtual = (uint64_t)(uintptr_t)pixels;
    mapping.mapping.physical_base = fb.physical_base;
    mapping.mapping.byte_length = fb.byte_length;
    mapping.mapping.mapped_length = fb.byte_length;
    mapping.mapping.mapped_pages = 1u;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);

    assert(nusantara_arm64_desktop_compositor_execute_wire_v1(&surface, wire, sizeof(wire), 2u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_OK);
    assert(result.commands_processed == 2u);
    assert(result.pixels_written == 3u);
    assert(pixels[4] == 0xccu && pixels[5] == 0xbbu && pixels[6] == 0xaau);
    assert(pixels[20] == 0x30u && pixels[21] == 0x20u && pixels[22] == 0x10u);

    assert(nusantara_arm64_desktop_compositor_execute_wire_v1(&surface, wire, 47u, 2u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT);
    assert(nusantara_arm64_desktop_compositor_execute_wire_v1(&surface, wire, sizeof(wire), 4097u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_TOO_MANY_COMMANDS);
    assert(nusantara_arm64_desktop_compositor_execute_wire_v1(&surface, 0, 0u, 1u, &result) == NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT);
    assert(nusantara_arm64_desktop_compositor_execute_wire_v1(&surface, wire, sizeof(wire), 2u, 0) == NUSANTARA_ARM64_DESKTOP_BRIDGE_INVALID_ARGUMENT);
    return 0;
}
