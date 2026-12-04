/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-native-surface.h"
#include <stdint.h>
#include <stddef.h>
#include <limits.h>

static int format_valid(nusantara_arm64_fdt_fb_format_t format)
{
    return format == NUSANTARA_ARM64_FDT_FB_A8R8G8B8 ||
           format == NUSANTARA_ARM64_FDT_FB_X8R8G8B8 ||
           format == NUSANTARA_ARM64_FDT_FB_A8B8G8R8 ||
           format == NUSANTARA_ARM64_FDT_FB_X8B8G8R8;
}

static int surface_valid(const nusantara_arm64_native_framebuffer_surface_t *s)
{
    uint64_t required;
    if (s == 0 || !s->active || s->pixels == 0 || s->width == 0u ||
        s->height == 0u || s->width > UINT32_MAX / 4u ||
        s->stride < s->width * 4u || !format_valid(s->format))
        return 0;
    if ((uint64_t)s->stride > UINT64_MAX / s->height)
        return 0;
    required = (uint64_t)s->stride * s->height;
    return required <= s->byte_length;
}

static void store_pixel(nusantara_arm64_native_framebuffer_surface_t *s,
                        uint32_t x, uint32_t y,
                        uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    uint8_t *p = s->pixels + (size_t)y * s->stride + (size_t)x * 4u;
    int bgr = s->format == NUSANTARA_ARM64_FDT_FB_A8R8G8B8 ||
              s->format == NUSANTARA_ARM64_FDT_FB_X8R8G8B8;
    p[0] = bgr ? blue : red;
    p[1] = green;
    p[2] = bgr ? red : blue;
    p[3] = (s->format == NUSANTARA_ARM64_FDT_FB_X8R8G8B8 ||
            s->format == NUSANTARA_ARM64_FDT_FB_X8B8G8R8) ? 0xffu : alpha;
}

nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_surface_bind(
    const nusantara_arm64_fdt_framebuffer_t *fb,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    nusantara_arm64_native_framebuffer_surface_t *surface)
{
    uint64_t required;
    if (surface != 0) {
        surface->pixels = 0;
        surface->byte_length = 0u;
        surface->width = 0u;
        surface->height = 0u;
        surface->stride = 0u;
        surface->format = 0;
        surface->active = 0;
    }
    if (fb == 0 || mapping == 0 || surface == 0)
        return NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_ARGUMENT;
    if (!mapping->active || mapping->requires_page_table_rebuild ||
        mapping->mapping.pixel_virtual == 0u ||
        mapping->mapping.mapped_pages == 0u)
        return NUSANTARA_ARM64_NATIVE_SURFACE_NOT_MAPPED;
    if (fb->physical_base == 0u || fb->byte_length == 0u ||
        fb->width == 0u || fb->height == 0u ||
        fb->width > UINT32_MAX / 4u ||
        fb->stride < fb->width * 4u || !format_valid(fb->format) ||
        mapping->mapping.physical_base != fb->physical_base ||
        mapping->mapping.byte_length != fb->byte_length ||
        mapping->mapping.mapped_length < fb->byte_length ||
        (uint64_t)fb->stride > UINT64_MAX / fb->height)
        return NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR;
    required = (uint64_t)fb->stride * fb->height;
    if (required > fb->byte_length)
        return NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR;
    surface->pixels = (uint8_t *)(uintptr_t)mapping->mapping.pixel_virtual;
    surface->byte_length = fb->byte_length;
    surface->width = fb->width;
    surface->height = fb->height;
    surface->stride = fb->stride;
    surface->format = fb->format;
    surface->active = 1;
    return NUSANTARA_ARM64_NATIVE_SURFACE_OK;
}

nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_put_pixel(
    nusantara_arm64_native_framebuffer_surface_t *s,
    uint32_t x, uint32_t y,
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    if (!surface_valid(s))
        return NUSANTARA_ARM64_NATIVE_SURFACE_NOT_MAPPED;
    if (x >= s->width || y >= s->height)
        return NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR;
    store_pixel(s, x, y, red, green, blue, alpha);
    return NUSANTARA_ARM64_NATIVE_SURFACE_OK;
}

nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_fill_rect(
    nusantara_arm64_native_framebuffer_surface_t *s,
    int32_t x, int32_t y, uint32_t width, uint32_t height,
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha,
    size_t *pixels_written)
{
    int64_t right, bottom, left, top, xx, yy;
    size_t count = 0u;
    if (pixels_written != 0) *pixels_written = 0u;
    if (!surface_valid(s))
        return NUSANTARA_ARM64_NATIVE_SURFACE_NOT_MAPPED;
    if (pixels_written == 0)
        return NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_ARGUMENT;
    right = (int64_t)x + (int64_t)width;
    bottom = (int64_t)y + (int64_t)height;
    left = x < 0 ? 0 : x;
    top = y < 0 ? 0 : y;
    if (right > (int64_t)s->width) right = s->width;
    if (bottom > (int64_t)s->height) bottom = s->height;
    if (right <= left || bottom <= top)
        return NUSANTARA_ARM64_NATIVE_SURFACE_OK;
    for (yy = top; yy < bottom; ++yy) {
        for (xx = left; xx < right; ++xx) {
            store_pixel(s, (uint32_t)xx, (uint32_t)yy, red, green, blue, alpha);
            ++count;
        }
    }
    *pixels_written = count;
    return NUSANTARA_ARM64_NATIVE_SURFACE_OK;
}

nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_blit_rgba(
    nusantara_arm64_native_framebuffer_surface_t *s,
    const uint8_t *source, size_t source_length,
    uint32_t source_width, uint32_t source_height, uint32_t source_stride,
    int32_t destination_x, int32_t destination_y,
    const nusantara_arm64_native_damage_rect_t *damage,
    size_t damage_count, size_t *pixels_written)
{
    uint64_t source_required;
    size_t total = 0u, d;
    if (pixels_written != 0) *pixels_written = 0u;
    if (!surface_valid(s))
        return NUSANTARA_ARM64_NATIVE_SURFACE_NOT_MAPPED;
    if (source == 0 || damage == 0 || pixels_written == 0 ||
        source_width == 0u || source_height == 0u ||
        source_width > UINT32_MAX / 4u || source_stride < source_width * 4u ||
        (uint64_t)source_stride > UINT64_MAX / source_height)
        return NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_ARGUMENT;
    source_required = (uint64_t)source_stride * source_height;
    if (source_required > source_length)
        return NUSANTARA_ARM64_NATIVE_SURFACE_SOURCE_TOO_SMALL;
    for (d = 0u; d < damage_count; ++d) {
        int64_t left = damage[d].x;
        int64_t top = damage[d].y;
        int64_t right = left + (int64_t)damage[d].width;
        int64_t bottom = top + (int64_t)damage[d].height;
        int64_t min_x = destination_x;
        int64_t min_y = destination_y;
        int64_t max_x = min_x + source_width;
        int64_t max_y = min_y + source_height;
        int64_t xx, yy;
        if (left < min_x) left = min_x;
        if (top < min_y) top = min_y;
        if (right > max_x) right = max_x;
        if (bottom > max_y) bottom = max_y;
        if (left < 0) left = 0;
        if (top < 0) top = 0;
        if (right > s->width) right = s->width;
        if (bottom > s->height) bottom = s->height;
        if (right <= left || bottom <= top) continue;
        for (yy = top; yy < bottom; ++yy) {
            for (xx = left; xx < right; ++xx) {
                uint32_t sx = (uint32_t)(xx - min_x);
                uint32_t sy = (uint32_t)(yy - min_y);
                const uint8_t *p = source + (size_t)sy * source_stride + (size_t)sx * 4u;
                store_pixel(s, (uint32_t)xx, (uint32_t)yy, p[0], p[1], p[2], p[3]);
                ++total;
            }
        }
    }
    *pixels_written = total;
    return NUSANTARA_ARM64_NATIVE_SURFACE_OK;
}
