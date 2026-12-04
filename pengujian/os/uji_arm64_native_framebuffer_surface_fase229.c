/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "framebuffer-native-surface.h"

int main(void)
{
    uint8_t pixels[4u * 3u * 4u];
    uint8_t source[2u * 2u * 4u] = {
        0x11,0x22,0x33,0x44, 0xaa,0xbb,0xcc,0xdd,
        0x01,0x02,0x03,0x04, 0xfe,0xdc,0xba,0x98
    };
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x900000), sizeof(pixels), 4u, 3u, 16u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_arm64_framebuffer_window_mapping_t mapping;
    nusantara_arm64_native_framebuffer_surface_t surface;
    nusantara_arm64_native_damage_rect_t damage[2] = {
        { 1, 1, 2u, 1u }, { -1, 0, 2u, 2u }
    };
    size_t written = 0u;
    memset(&mapping, 0, sizeof(mapping));
    memset(&surface, 0xa5, sizeof(surface));
    memset(pixels, 0, sizeof(pixels));

    mapping.active = 1;
    mapping.mapping.pixel_virtual = (uint64_t)(uintptr_t)pixels;
    mapping.mapping.physical_base = fb.physical_base;
    mapping.mapping.byte_length = fb.byte_length;
    mapping.mapping.mapped_length = fb.byte_length;
    mapping.mapping.mapped_pages = 1u;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(surface.active == 1 && surface.width == 4u && surface.height == 3u);
    assert(nusantara_arm64_native_framebuffer_put_pixel(&surface, 0u, 0u, 0x12,0x34,0x56,0x78) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(pixels[0] == 0x56 && pixels[1] == 0x34 && pixels[2] == 0x12 && pixels[3] == 0xff);
    assert(nusantara_arm64_native_framebuffer_put_pixel(&surface, 4u, 0u, 1,2,3,4) == NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR);

    assert(nusantara_arm64_native_framebuffer_fill_rect(&surface, -1, 1, 3u, 5u, 9,8,7,6, &written) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(written == 4u);
    assert(pixels[(1u * 4u + 0u) * 4u] == 7u);
    assert(pixels[(2u * 4u + 1u) * 4u] == 7u);
    assert(nusantara_arm64_native_framebuffer_fill_rect(&surface, 0, 0, 1u, 1u, 0,0,0,0, NULL) == NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_ARGUMENT);

    assert(nusantara_arm64_native_framebuffer_blit_rgba(&surface, source, sizeof(source), 2u, 2u, 8u, 1, 0, damage, 2u, &written) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(written == 4u);
    /* X8R8G8B8 stores B,G,R,255. */
    assert(pixels[(0u * 4u + 0u) * 4u] == 0x33);
    assert(pixels[(0u * 4u + 0u) * 4u + 1u] == 0x22);
    assert(pixels[(0u * 4u + 0u) * 4u + 2u] == 0x11);
    assert(pixels[(0u * 4u + 0u) * 4u + 3u] == 0xff);
    assert(nusantara_arm64_native_framebuffer_blit_rgba(&surface, source, 8u, 2u, 2u, 8u, 0, 0, damage, 2u, &written) == NUSANTARA_ARM64_NATIVE_SURFACE_SOURCE_TOO_SMALL);

    mapping.active = 0;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_NOT_MAPPED);
    assert(surface.active == 0);
    mapping.active = 1;
    mapping.requires_page_table_rebuild = 1;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_NOT_MAPPED);
    mapping.requires_page_table_rebuild = 0;
    mapping.mapping.physical_base++;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR);
    mapping.mapping.physical_base = fb.physical_base;
    mapping.mapping.mapped_length = fb.byte_length - 1u;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR);
    mapping.mapping.mapped_length = fb.byte_length;

    fb.format = NUSANTARA_ARM64_FDT_FB_X8B8G8R8;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(nusantara_arm64_native_framebuffer_put_pixel(&surface, 0u, 0u, 0x12,0x34,0x56,0x78) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(pixels[0] == 0x12 && pixels[1] == 0x34 && pixels[2] == 0x56 && pixels[3] == 0xff);
    fb.format = NUSANTARA_ARM64_FDT_FB_A8B8G8R8;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(nusantara_arm64_native_framebuffer_put_pixel(&surface, 0u, 0u, 0x12,0x34,0x56,0x78) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(pixels[0] == 0x12 && pixels[1] == 0x34 && pixels[2] == 0x56 && pixels[3] == 0x78);

    fb.format = NUSANTARA_ARM64_FDT_FB_A8R8G8B8;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(nusantara_arm64_native_framebuffer_put_pixel(&surface, 0u, 0u, 0x12,0x34,0x56,0x78) == NUSANTARA_ARM64_NATIVE_SURFACE_OK);
    assert(pixels[0] == 0x56 && pixels[1] == 0x34 && pixels[2] == 0x12 && pixels[3] == 0x78);

    fb.stride = 8u;
    assert(nusantara_arm64_native_framebuffer_surface_bind(&fb, &mapping, &surface) == NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR);
    return 0;
}
