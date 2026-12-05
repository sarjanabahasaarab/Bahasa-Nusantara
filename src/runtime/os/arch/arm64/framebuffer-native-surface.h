/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_NATIVE_SURFACE_H
#define NUSANTARA_ARM64_FRAMEBUFFER_NATIVE_SURFACE_H
#include <stddef.h>
#include <stdint.h>
#include "framebuffer-window-map.h"

typedef enum nusantara_arm64_native_surface_status {
    NUSANTARA_ARM64_NATIVE_SURFACE_OK = 0,
    NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_ARGUMENT,
    NUSANTARA_ARM64_NATIVE_SURFACE_NOT_MAPPED,
    NUSANTARA_ARM64_NATIVE_SURFACE_INVALID_DESCRIPTOR,
    NUSANTARA_ARM64_NATIVE_SURFACE_SOURCE_TOO_SMALL
} nusantara_arm64_native_surface_status_t;

typedef struct nusantara_arm64_native_framebuffer_surface {
    uint8_t *pixels;
    uint64_t byte_length;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
    nusantara_arm64_fdt_fb_format_t format;
    int active;
} nusantara_arm64_native_framebuffer_surface_t;

typedef struct nusantara_arm64_native_damage_rect {
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
} nusantara_arm64_native_damage_rect_t;

/*
 * Bind only to a live, complete ARM64 framebuffer-window mapping. This module
 * does not create mappings, change MMU state, or own the mapping lease.
 */
nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_surface_bind(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    nusantara_arm64_native_framebuffer_surface_t *surface);

nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_put_pixel(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    uint32_t x, uint32_t y,
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);

nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_fill_rect(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    int32_t x, int32_t y, uint32_t width, uint32_t height,
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha,
    size_t *pixels_written);

/*
 * Copy RGBA8888 source pixels into clipped damage rectangles. Damage uses
 * destination-screen coordinates; source coordinates are derived from
 * destination_x/destination_y. Source and target bounds are checked.
 */
nusantara_arm64_native_surface_status_t
nusantara_arm64_native_framebuffer_blit_rgba(
    nusantara_arm64_native_framebuffer_surface_t *surface,
    const uint8_t *source, size_t source_length,
    uint32_t source_width, uint32_t source_height, uint32_t source_stride,
    int32_t destination_x, int32_t destination_y,
    const nusantara_arm64_native_damage_rect_t *damage,
    size_t damage_count, size_t *pixels_written);

#endif
