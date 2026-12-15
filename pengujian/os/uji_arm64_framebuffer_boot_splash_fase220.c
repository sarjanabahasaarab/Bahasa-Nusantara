/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "framebuffer-boot-splash.h"
int nusantara_arm64_fdt_framebuffer_validate(
    const nusantara_arm64_fdt_framebuffer_t *fb, uint64_t page,
    nusantara_os_memory_extent_t *span)
{
    if (!fb || !span || page != 4096u || fb->byte_length == 0u) return 0;
    span->base = fb->physical_base & ~UINT64_C(4095);
    span->length = (fb->byte_length + 4095u) & ~UINT64_C(4095);
    return 1;
}
int main(void)
{
    uint8_t pixels[64u * 48u * 4u];
    uint8_t frame_zero[sizeof(pixels)];
    uint8_t frame_five[sizeof(pixels)];
    uint8_t frame_wrap[sizeof(pixels)];
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x900000), sizeof(pixels), 64u, 48u, 64u * 4u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_arm64_framebuffer_window_mapping_t map;
    memset(&map, 0, sizeof(map));
    memset(pixels, 0, sizeof(pixels));
    map.mapping.pixel_virtual = (uint64_t)(uintptr_t)pixels;
    map.mapping.physical_base = fb.physical_base;
    map.mapping.byte_length = fb.byte_length;
    map.mapping.mapped_length = fb.byte_length;
    map.mapping.mapped_pages = 3u;
    assert(nusantara_arm64_framebuffer_boot_splash_draw(&fb, &map) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_NOT_MAPPED);
    assert(nusantara_arm64_framebuffer_boot_splash_draw_frame(&fb, &map, 2u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_NOT_MAPPED);
    assert(pixels[0] == 0u);
    map.active = 1;
    assert(nusantara_arm64_framebuffer_boot_splash_draw(&fb, &map) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    assert(pixels[0] != 0u || pixels[1] != 0u || pixels[2] != 0u);
    assert(nusantara_arm64_framebuffer_boot_splash_draw_frame(&fb, &map, 0u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    memcpy(frame_zero, pixels, sizeof(pixels));
    assert(nusantara_arm64_framebuffer_boot_splash_draw_frame(&fb, &map, 5u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    memcpy(frame_five, pixels, sizeof(pixels));
    assert(memcmp(frame_zero, frame_five, sizeof(pixels)) != 0);
    assert(nusantara_arm64_framebuffer_boot_splash_draw_frame(&fb, &map, 44u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    memcpy(frame_wrap, pixels, sizeof(pixels));
    assert(memcmp(frame_zero, frame_wrap, sizeof(pixels)) == 0);
    assert(nusantara_arm64_framebuffer_boot_splash_draw_frame(&fb, &map, 1u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    map.requires_page_table_rebuild = 1;
    memset(pixels, 0, sizeof(pixels));
    assert(nusantara_arm64_framebuffer_boot_splash_draw(&fb, &map) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_NOT_MAPPED);
    assert(pixels[0] == 0u);
    map.requires_page_table_rebuild = 0;
    map.active = 0;
    assert(nusantara_arm64_framebuffer_boot_splash_draw(&fb, &map) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_NOT_MAPPED);
    map.active = 1;
    fb.width = 32u;
    assert(nusantara_arm64_framebuffer_boot_splash_draw(&fb, &map) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_TOO_SMALL);
    fb.width = 64u;
    map.mapping.physical_base++;
    assert(nusantara_arm64_framebuffer_boot_splash_draw(&fb, &map) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_SURFACE);
    return 0;
}
