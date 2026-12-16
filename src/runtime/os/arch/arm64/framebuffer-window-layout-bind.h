/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_LAYOUT_BIND_H
#define NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_LAYOUT_BIND_H
#include "kernel-va-layout.h"
#include "framebuffer-window.h"
typedef enum nusantara_arm64_framebuffer_window_bind_status {
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_LAYOUT_INVALID,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_WINDOW_ERROR
} nusantara_arm64_framebuffer_window_bind_status_t;
/*
 * Initialize the framebuffer VA allocator exclusively from the framebuffer
 * region of a previously validated kernel VA layout. The allocator metadata
 * remains caller-owned. The caller must serialize allocator operations.
 */
nusantara_arm64_framebuffer_window_bind_status_t
nusantara_arm64_framebuffer_window_bind_layout(
    const nusantara_arm64_kernel_va_layout_t *layout,
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_entry_t *entries,
    size_t capacity);
#endif
