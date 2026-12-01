/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-window-layout-bind.h"
static nusantara_arm64_kernel_va_region_t regions[5] = {
    {NUSANTARA_ARM64_KERNEL_VA_IMAGE, 0x10000000u, 0x200000u},
    {NUSANTARA_ARM64_KERNEL_VA_STACK, 0x10200000u, 0x100000u},
    {NUSANTARA_ARM64_KERNEL_VA_HEAP, 0x10300000u, 0x400000u},
    {NUSANTARA_ARM64_KERNEL_VA_PAGE_TABLES, 0x10700000u, 0x100000u},
    {NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW, 0x10800000u, 0x800000u}
};
int main(void)
{
    nusantara_arm64_kernel_va_layout_t layout;
    nusantara_arm64_framebuffer_window_t window;
    nusantara_arm64_framebuffer_window_entry_t entries[3];
    nusantara_arm64_framebuffer_window_lease_t lease;
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_OK);
    assert(nusantara_arm64_framebuffer_window_bind_layout(
        &layout, &window, entries, 3u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_OK);
    assert(window.base == UINT64_C(0x10800000));
    assert(window.length == UINT64_C(0x800000));
    assert(window.capacity == 3u);
    assert(nusantara_arm64_framebuffer_window_allocate(
        &window, 5000u, &lease) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(lease.base == UINT64_C(0x10800000));
    assert(lease.length == UINT64_C(8192));
    assert(nusantara_arm64_framebuffer_window_release(
        &window, &lease) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    /* A failed layout validation must not initialize or overwrite allocator. */
    regions[4].base = regions[3].base;
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_OVERLAP);
    window.base = UINT64_C(0xfeed0000);
    assert(nusantara_arm64_framebuffer_window_bind_layout(
        &layout, &window, entries, 3u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_LAYOUT_INVALID);
    assert(window.base == UINT64_C(0xfeed0000));
    regions[4].base = UINT64_C(0x10800000);
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_OK);
    assert(nusantara_arm64_framebuffer_window_bind_layout(
        &layout, &window, entries, 0u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_INVALID_ARGUMENT);
    return 0;
}
