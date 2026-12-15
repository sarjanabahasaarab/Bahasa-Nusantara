/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_H
#define NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_H
#include "framebuffer-boot-plan.h"
#include "framebuffer-boot-splash.h"
typedef enum nusantara_arm64_framebuffer_boot_activate_status {
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_MAP_FAILED,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_PARTIAL_MAP,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_SPLASH_FAILED
} nusantara_arm64_framebuffer_boot_activate_status_t;
/*
 * Call only after EL1 translation is enabled and the kernel VA window and
 * page-table allocator are live. The mapping is retained in result for the
 * entire display lifetime; do not discard it or release its lease.
 */
nusantara_arm64_framebuffer_boot_activate_status_t
nusantara_arm64_framebuffer_boot_splash_activate(
    const nusantara_arm64_framebuffer_boot_plan_t *plan,
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_mmu_t *mmu,
    nusantara_arm64_framebuffer_window_mapping_t *result,
    nusantara_arm64_framebuffer_splash_status_t *splash_status);

/* Render subsequent boot-progress frames through the mapping retained by
 * activate(). The caller controls pacing and keeps the mapping lease alive. */
nusantara_arm64_framebuffer_splash_status_t
nusantara_arm64_framebuffer_boot_splash_render_frame(
    const nusantara_arm64_framebuffer_boot_plan_t *plan,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    uint32_t frame);
#endif
