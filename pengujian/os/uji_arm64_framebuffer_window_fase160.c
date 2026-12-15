/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-window.h"
int main(void)
{
    nusantara_arm64_framebuffer_window_t window;
    nusantara_arm64_framebuffer_window_entry_t entries[4];
    nusantara_arm64_framebuffer_window_lease_t a, b, c, stale;
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400000), UINT64_C(0x10000),
        entries, 4u) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(nusantara_arm64_framebuffer_window_allocate(
        &window, 5000u, &a) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(a.base == UINT64_C(0x400000) && a.length == UINT64_C(8192));
    assert(nusantara_arm64_framebuffer_window_allocate(
        &window, 4096u, &b) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(b.base == UINT64_C(0x402000) && b.length == UINT64_C(4096));
    stale = a;
    assert(nusantara_arm64_framebuffer_window_release(
        &window, &a) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(nusantara_arm64_framebuffer_window_allocate(
        &window, 4096u, &c) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(c.base == UINT64_C(0x400000));
    assert(nusantara_arm64_framebuffer_window_release(
        &window, &stale) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_STALE_LEASE);
    assert(nusantara_arm64_framebuffer_window_allocate(
        &window, UINT64_C(0x100000), &stale) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_EXHAUSTED);
    assert(nusantara_arm64_framebuffer_window_release(
        &window, &b) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(nusantara_arm64_framebuffer_window_release(
        &window, &c) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400001), UINT64_C(0x10000),
        entries, 4u) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR);
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x0000fffffffff000), UINT64_C(0x2000),
        entries, 4u) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR);
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400000), UINT64_C(0x10000),
        entries, 0u) == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_INVALID_ARGUMENT);
    return 0;
}
