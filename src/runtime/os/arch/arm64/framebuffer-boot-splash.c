/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-boot-splash.h"
#include <stdint.h>
#include <stddef.h>
static void pixel(uint8_t *base, const nusantara_arm64_fdt_framebuffer_t *fb,
                  uint32_t x, uint32_t y, uint8_t red, uint8_t green,
                  uint8_t blue)
{
    uint8_t *p = base + (size_t)y * fb->stride + (size_t)x * 4u;
    int bgr = fb->format == NUSANTARA_ARM64_FDT_FB_A8R8G8B8 ||
              fb->format == NUSANTARA_ARM64_FDT_FB_X8R8G8B8;
    p[0] = bgr ? blue : red;
    p[1] = green;
    p[2] = bgr ? red : blue;
    p[3] = 0xffu;
}
static void rect(uint8_t *base, const nusantara_arm64_fdt_framebuffer_t *fb,
                 uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                 uint8_t r, uint8_t g, uint8_t b)
{
    uint32_t yy, xx;
    for (yy = y; yy < y + h && yy < fb->height; ++yy)
        for (xx = x; xx < x + w && xx < fb->width; ++xx)
            pixel(base, fb, xx, yy, r, g, b);
}
static void line(uint8_t *base, const nusantara_arm64_fdt_framebuffer_t *fb,
                 int x0, int y0, int x1, int y1,
                 uint8_t r, uint8_t g, uint8_t b)
{
    int dx = x1 >= x0 ? x1 - x0 : x0 - x1;
    int sx = x0 < x1 ? 1 : -1;
    int dy = -(y1 >= y0 ? y1 - y0 : y0 - y1);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (x0 >= 0 && y0 >= 0 && (uint32_t)x0 < fb->width &&
            (uint32_t)y0 < fb->height)
            pixel(base, fb, (uint32_t)x0, (uint32_t)y0, r, g, b);
        if (x0 == x1 && y0 == y1) break;
        {
            int twice = 2 * err;
            if (twice >= dy) { err += dy; x0 += sx; }
            if (twice <= dx) { err += dx; y0 += sy; }
        }
    }
}
nusantara_arm64_framebuffer_splash_status_t
nusantara_arm64_framebuffer_boot_splash_draw(
    const nusantara_arm64_fdt_framebuffer_t *fb,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping)
{
    uint64_t minimum_stride, last_byte;
    uint8_t *base;
    uint32_t unit, emblem, left, top, cx, y, x;
    if (fb == 0 || mapping == 0)
        return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_ARGUMENT;
    if (!mapping->active || mapping->requires_page_table_rebuild ||
        mapping->mapping.mapped_pages == 0u ||
        mapping->mapping.pixel_virtual == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_NOT_MAPPED;
    if (fb->width == 0u || fb->height == 0u || fb->byte_length == 0u ||
        fb->stride == 0u || fb->width > UINT32_MAX / 4u)
        return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_SURFACE;
    minimum_stride = (uint64_t)fb->width * 4u;
    if (fb->stride < minimum_stride ||
        (uint64_t)fb->stride > UINT64_MAX / fb->height)
        return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_SURFACE;
    last_byte = (uint64_t)fb->stride * fb->height;
    if (last_byte > fb->byte_length ||
        mapping->mapping.byte_length < fb->byte_length ||
        mapping->mapping.physical_base != fb->physical_base ||
        mapping->mapping.mapped_length < mapping->mapping.byte_length ||
        (fb->format != NUSANTARA_ARM64_FDT_FB_A8R8G8B8 &&
         fb->format != NUSANTARA_ARM64_FDT_FB_X8R8G8B8 &&
         fb->format != NUSANTARA_ARM64_FDT_FB_A8B8G8R8 &&
         fb->format != NUSANTARA_ARM64_FDT_FB_X8B8G8R8))
        return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_SURFACE;
    if (fb->width < 64u || fb->height < 48u)
        return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_TOO_SMALL;
    base = (uint8_t *)(uintptr_t)mapping->mapping.pixel_virtual;
    for (y = 0u; y < fb->height; ++y) {
        uint8_t shade = (uint8_t)(36u - (27u * y) / (fb->height - 1u));
        rect(base, fb, 0u, y, fb->width, 1u, shade / 2u, shade / 2u + 3u,
             shade + 9u);
    }
    unit = fb->width / 32u;
    if (unit > fb->height / 24u) unit = fb->height / 24u;
    if (unit == 0u) unit = 1u;
    emblem = 20u * unit;
    left = (fb->width - emblem) / 2u;
    top = (fb->height - emblem) / 2u;
    cx = left + 10u * unit;
    rect(base, fb, left, top, emblem, unit / 2u + 1u, 214u, 168u, 79u);
    rect(base, fb, left, top + emblem - (unit / 2u + 1u),
         emblem, unit / 2u + 1u, 214u, 168u, 79u);
    rect(base, fb, left, top, unit / 2u + 1u, emblem, 214u, 168u, 79u);
    rect(base, fb, left + emblem - (unit / 2u + 1u), top,
         unit / 2u + 1u, emblem, 214u, 168u, 79u);
    y = top;
    line(base, fb, (int)cx, (int)(y + 3u*unit), (int)(cx - 2u*unit),
         (int)(y + 5u*unit), 255u, 240u, 176u);
    line(base, fb, (int)(cx - 2u*unit), (int)(y + 5u*unit), (int)cx,
         (int)(y + 4u*unit), 255u, 240u, 176u);
    line(base, fb, (int)cx, (int)(y + 4u*unit), (int)(cx + 2u*unit),
         (int)(y + 5u*unit), 255u, 240u, 176u);
    line(base, fb, (int)(cx - 4u*unit), (int)(y + 10u*unit),
         (int)(cx - 4u*unit), (int)(y + 15u*unit), 255u, 240u, 176u);
    line(base, fb, (int)(cx + 4u*unit), (int)(y + 10u*unit),
         (int)(cx + 4u*unit), (int)(y + 15u*unit), 255u, 240u, 176u);
    line(base, fb, (int)(cx - 4u*unit), (int)(y + 10u*unit),
         (int)(cx + 4u*unit), (int)(y + 10u*unit), 214u, 168u, 79u);
    line(base, fb, (int)(cx - 2u*unit), (int)(y + 15u*unit),
         (int)cx, (int)(y + 10u*unit), 214u, 168u, 79u);
    line(base, fb, (int)cx, (int)(y + 10u*unit),
         (int)(cx + 2u*unit), (int)(y + 15u*unit), 214u, 168u, 79u);
    x = left + 3u * unit;
    rect(base, fb, x, top + 18u*unit, 14u*unit, unit, 197u, 43u, 59u);
    rect(base, fb, x, top + 19u*unit, 14u*unit, unit, 248u, 250u, 252u);
#if defined(__aarch64__)
    /* Ensure the first splash image reaches the display controller. */
    __asm__ volatile("dsb oshst" ::: "memory");
#endif
    return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK;
}

nusantara_arm64_framebuffer_splash_status_t
nusantara_arm64_framebuffer_boot_splash_draw_frame(
    const nusantara_arm64_fdt_framebuffer_t *fb,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    uint32_t frame)
{
    uint32_t unit, emblem, left, top, stripe_x, stripe_width, dash_width;
    uint64_t travel, period, phase, forward;
    uint32_t red_x, white_x;
    nusantara_arm64_framebuffer_splash_status_t status;

    status = nusantara_arm64_framebuffer_boot_splash_draw(fb, mapping);
    if (status != NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK)
        return status;

    unit = fb->width / 32u;
    if (unit > fb->height / 24u)
        unit = fb->height / 24u;
    if (unit == 0u)
        unit = 1u;

    emblem = 20u * unit;
    left = (fb->width - emblem) / 2u;
    top = (fb->height - emblem) / 2u;
    stripe_x = left + 3u * unit;
    stripe_width = 14u * unit;
    dash_width = 3u * unit;
    travel = (uint64_t)(stripe_width - dash_width);
    period = travel == 0u ? 1u : travel * 2u;
    phase = (uint64_t)frame % period;
    forward = phase <= travel ? phase : period - phase;

    /* Red and white loading dashes move in opposite directions. The base
     * stripes are redrawn by the static renderer on every frame, so old dash
     * positions are cleared without a separate framebuffer read operation. */
    red_x = stripe_x + (uint32_t)forward;
    white_x = stripe_x + (uint32_t)(travel - forward);
    {
        uint8_t *base = (uint8_t *)(uintptr_t)mapping->mapping.pixel_virtual;
        rect(base, fb, red_x, top + 18u * unit, dash_width, unit,
             255u, 92u, 104u);
        rect(base, fb, white_x, top + 19u * unit, dash_width, unit,
             255u, 255u, 255u);
    }
#if defined(__aarch64__)
    /* Publish the animated loading dashes after their pixel stores. */
    __asm__ volatile("dsb oshst" ::: "memory");
#endif
    return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK;
}
