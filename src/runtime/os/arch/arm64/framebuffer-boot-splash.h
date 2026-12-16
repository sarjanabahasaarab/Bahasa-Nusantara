/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_BOOT_SPLASH_H
#define NUSANTARA_ARM64_FRAMEBUFFER_BOOT_SPLASH_H
#include "framebuffer-window-map.h"
/*
 * Draw the native NUSANTARA identity only through a live, fully mapped
 * framebuffer window. The caller owns MMU setup and mapping lifetime.
 */
typedef enum nusantara_arm64_framebuffer_splash_status {
    NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_NOT_MAPPED,
    NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_SURFACE,
    NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_TOO_SMALL
} nusantara_arm64_framebuffer_splash_status_t;
nusantara_arm64_framebuffer_splash_status_t
nusantara_arm64_framebuffer_boot_splash_draw(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping);

/* Draw one deterministic loading-animation frame. The caller owns pacing and
 * must supply a monotonically increasing frame counter while booting. */
nusantara_arm64_framebuffer_splash_status_t
nusantara_arm64_framebuffer_boot_splash_draw_frame(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    uint32_t frame);
#endif
