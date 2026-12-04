/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "desktop-compositor-handle-registry-v1.h"

int main(void)
{
    uint8_t pixels[4u * 2u * 4u];
    const uint8_t wire[24] = {
        1,0,0,0, 1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0x11,0x22,0x33,0xff
    };
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x930000), sizeof(pixels), 4u, 2u, 16u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_arm64_framebuffer_window_mapping_t mapping;
    nusantara_arm64_native_framebuffer_surface_t surface;
    nusantara_arm64_desktop_bridge_result_t result;
    uint32_t handle = 0u, second = 0u;
    size_t i;

    memset(pixels, 0, sizeof(pixels));
    memset(&mapping, 0, sizeof(mapping));
    mapping.active = 1;
    mapping.mapping.pixel_virtual = (uint64_t)(uintptr_t)pixels;
    mapping.mapping.physical_base = fb.physical_base;
    mapping.mapping.byte_length = fb.byte_length;
    mapping.mapping.mapped_length = fb.byte_length;
    mapping.mapping.mapped_pages = 1u;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);

    assert(nusantara_arm64_desktop_surface_register_v1(&surface, &handle) == NUSANTARA_ARM64_DESKTOP_HANDLE_OK);
    assert(handle != 0u);
    assert(nusantara_arm64_desktop_surface_register_v1(&surface, &second) == NUSANTARA_ARM64_DESKTOP_HANDLE_OK);
    assert(second != handle);

    assert(nusantara_arm64_desktop_execute_wire_handle_v1(handle, wire, sizeof(wire), 1u, &result) == NUSANTARA_ARM64_DESKTOP_HANDLE_OK);
    assert(result.commands_processed == 1u && result.pixels_written == 1u);
    assert(pixels[4] == 0x33u && pixels[5] == 0x22u && pixels[6] == 0x11u);

    assert(nusantara_arm64_desktop_execute_wire_handle_v1(0u, wire, sizeof(wire), 1u, &result) == NUSANTARA_ARM64_DESKTOP_HANDLE_INVALID_ARGUMENT);
    assert(nusantara_arm64_desktop_execute_wire_handle_v1(UINT32_MAX, wire, sizeof(wire), 1u, &result) == NUSANTARA_ARM64_DESKTOP_HANDLE_NOT_FOUND);
    assert(nusantara_arm64_desktop_execute_wire_handle_v1(handle, wire, 23u, 1u, &result) == NUSANTARA_ARM64_DESKTOP_HANDLE_EXECUTION_FAILED);
    assert(nusantara_arm64_desktop_surface_unregister_v1(handle) == NUSANTARA_ARM64_DESKTOP_HANDLE_OK);
    assert(nusantara_arm64_desktop_surface_unregister_v1(handle) == NUSANTARA_ARM64_DESKTOP_HANDLE_NOT_FOUND);
    assert(nusantara_arm64_desktop_execute_wire_handle_v1(handle, wire, sizeof(wire), 1u, &result) == NUSANTARA_ARM64_DESKTOP_HANDLE_NOT_FOUND);
    assert(nusantara_arm64_desktop_surface_unregister_v1(second) == NUSANTARA_ARM64_DESKTOP_HANDLE_OK);
    assert(nusantara_arm64_desktop_surface_unregister_v1(0u) == NUSANTARA_ARM64_DESKTOP_HANDLE_INVALID_ARGUMENT);

    /* Registry slots are reusable, but handles remain unique across unregister. */
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_HANDLE_REGISTRY_CAPACITY; ++i) {
        uint32_t h = 0u;
        assert(nusantara_arm64_desktop_surface_register_v1(&surface, &h) == NUSANTARA_ARM64_DESKTOP_HANDLE_OK);
        assert(h != 0u);
        assert(nusantara_arm64_desktop_surface_unregister_v1(h) == NUSANTARA_ARM64_DESKTOP_HANDLE_OK);
    }
    return 0;
}
