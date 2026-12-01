/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_H
#define NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_H
#include "framebuffer-boot-handoff.h"
#include "framebuffer-window-layout-bind.h"
typedef enum nusantara_arm64_framebuffer_boot_plan_status {
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_READY = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_ABSENT,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_INVALID_HANDOFF,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_INVALID_LAYOUT,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_WINDOW_TOO_SMALL,
    NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_WINDOW_ERROR
} nusantara_arm64_framebuffer_boot_plan_status_t;
typedef struct nusantara_arm64_framebuffer_boot_plan {
    nusantara_arm64_fdt_framebuffer_t framebuffer;
    nusantara_os_memory_extent_t physical_span;
    nusantara_arm64_framebuffer_memory_kind_t memory_kind;
    uint64_t virtual_window_base;
    uint64_t virtual_window_length;
    uint64_t required_mapping_length;
} nusantara_arm64_framebuffer_boot_plan_t;
/* Prepare a validated plan only; no lease, PTE, or MMU activation occurs. */
nusantara_arm64_framebuffer_boot_plan_status_t
nusantara_arm64_framebuffer_boot_plan_prepare(
    const nusantara_arm64_framebuffer_boot_handoff_t *handoff,
    const nusantara_arm64_kernel_va_layout_t *layout,
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_entry_t *entries,
    size_t capacity,
    nusantara_arm64_framebuffer_boot_plan_t *plan);
#endif
