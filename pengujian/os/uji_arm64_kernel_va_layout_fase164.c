/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "kernel-va-layout.h"
static nusantara_arm64_kernel_va_region_t valid_regions[5] = {
    {NUSANTARA_ARM64_KERNEL_VA_IMAGE, UINT64_C(0xffff000000000000), 0x200000u},
    {NUSANTARA_ARM64_KERNEL_VA_STACK, UINT64_C(0xffff000000200000), 0x100000u},
    {NUSANTARA_ARM64_KERNEL_VA_HEAP, UINT64_C(0xffff000000300000), 0x400000u},
    {NUSANTARA_ARM64_KERNEL_VA_PAGE_TABLES, UINT64_C(0xffff000000700000), 0x100000u},
    {NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW, UINT64_C(0xffff000000800000), 0x800000u}
};
int main(void)
{
    nusantara_arm64_kernel_va_layout_t layout;
    uint64_t base, length;
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, valid_regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_OK);
    assert(layout.valid == 1);
    assert(nusantara_arm64_kernel_va_framebuffer_window(
        &layout, &base, &length) == NUSANTARA_ARM64_KERNEL_VA_OK);
    assert(base == UINT64_C(0xffff000000800000));
    assert(length == 0x800000u);
    valid_regions[4].base = valid_regions[3].base;
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, valid_regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_OVERLAP);
    assert(layout.valid == 0);
    assert(nusantara_arm64_kernel_va_framebuffer_window(
        &layout, &base, &length) == NUSANTARA_ARM64_KERNEL_VA_INVALID_ARGUMENT);
    valid_regions[4].base = UINT64_C(0xffff000000800001);
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, valid_regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_INVALID_RANGE);
    valid_regions[4].base = UINT64_C(0xffff000000800000);
    valid_regions[4].length = UINT64_C(0x1000000000000);
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, valid_regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_INVALID_RANGE);
    valid_regions[4].length = 0x800000u;
    valid_regions[4].kind = NUSANTARA_ARM64_KERNEL_VA_HEAP;
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, valid_regions, 5u) == NUSANTARA_ARM64_KERNEL_VA_MISSING_REGION);
    assert(nusantara_arm64_kernel_va_layout_init(
        &layout, valid_regions, 4u) == NUSANTARA_ARM64_KERNEL_VA_INVALID_ARGUMENT);
    return 0;
}
