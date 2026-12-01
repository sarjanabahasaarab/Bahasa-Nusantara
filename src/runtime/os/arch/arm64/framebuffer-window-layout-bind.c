/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-window-layout-bind.h"
nusantara_arm64_framebuffer_window_bind_status_t
nusantara_arm64_framebuffer_window_bind_layout(
    const nusantara_arm64_kernel_va_layout_t *layout,
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_entry_t *entries,
    size_t capacity)
{
    uint64_t base = 0u, length = 0u;
    nusantara_arm64_kernel_va_status_t layout_status;
    nusantara_arm64_framebuffer_window_status_t window_status;
    if (layout == 0 || window == 0 || entries == 0 || capacity == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_INVALID_ARGUMENT;
    layout_status = nusantara_arm64_kernel_va_framebuffer_window(
        layout, &base, &length);
    if (layout_status != NUSANTARA_ARM64_KERNEL_VA_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_LAYOUT_INVALID;
    window_status = nusantara_arm64_framebuffer_window_init(
        window, base, length, entries, capacity);
    if (window_status != NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_WINDOW_ERROR;
    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_OK;
}
