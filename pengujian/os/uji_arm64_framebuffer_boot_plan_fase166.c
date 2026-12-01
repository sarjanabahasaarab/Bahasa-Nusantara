/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-boot-plan.h"
static nusantara_arm64_kernel_va_region_t regions[5] = {
    {NUSANTARA_ARM64_KERNEL_VA_IMAGE, 0x10000000u, 0x200000u},
    {NUSANTARA_ARM64_KERNEL_VA_STACK, 0x10200000u, 0x100000u},
    {NUSANTARA_ARM64_KERNEL_VA_HEAP, 0x10300000u, 0x400000u},
    {NUSANTARA_ARM64_KERNEL_VA_PAGE_TABLES, 0x10700000u, 0x100000u},
    {NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW, 0x10800000u, 0x800000u}
};
int nusantara_arm64_fdt_framebuffer_validate(
    const nusantara_arm64_fdt_framebuffer_t *fb, uint64_t page_size,
    nusantara_os_memory_extent_t *span)
{
    uint64_t end, lo, hi;
    if (fb == 0 || span == 0 || page_size != 4096u ||
        fb->physical_base == 0u || fb->byte_length == 0u ||
        fb->physical_base > UINT64_MAX - fb->byte_length)
        return 0;
    end = fb->physical_base + fb->byte_length;
    lo = fb->physical_base & ~(page_size - 1u);
    if (end > UINT64_MAX - (page_size - 1u)) return 0;
    hi = (end + page_size - 1u) & ~(page_size - 1u);
    span->base = lo;
    span->length = hi - lo;
    return span->length != 0u;
}
int main(void)
{
    nusantara_arm64_kernel_va_layout_t layout;
    nusantara_arm64_framebuffer_boot_handoff_t handoff = {0};
    nusantara_arm64_framebuffer_window_t window = {0};
    nusantara_arm64_framebuffer_window_entry_t entries[2];
    nusantara_arm64_framebuffer_boot_plan_t plan;
    assert(nusantara_arm64_kernel_va_layout_init(&layout, regions, 5u) ==
        NUSANTARA_ARM64_KERNEL_VA_OK);
    assert(nusantara_arm64_framebuffer_boot_plan_prepare(
        &handoff, &layout, &window, entries, 2u, &plan) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_ABSENT);
    assert(window.base == 0u);
    handoff.state = NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID;
    handoff.framebuffer.physical_base = 0x50000003u;
    handoff.framebuffer.byte_length = 0x5000u;
    handoff.framebuffer.width = 640u;
    handoff.framebuffer.height = 480u;
    handoff.framebuffer.stride = 2560u;
    handoff.framebuffer.format = NUSANTARA_ARM64_FDT_FB_X8R8G8B8;
    handoff.physical_span.base = 0x50000000u;
    handoff.physical_span.length = 0x6000u;
    handoff.memory_kind = NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY;
    assert(nusantara_arm64_framebuffer_boot_plan_prepare(
        &handoff, &layout, &window, entries, 2u, &plan) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_READY);
    assert(plan.virtual_window_base == 0x10800000u);
    assert(plan.virtual_window_length == 0x800000u);
    assert(plan.required_mapping_length == 0x6000u);
    assert(plan.memory_kind == NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY);
    assert(window.base == plan.virtual_window_base);
    handoff.physical_span.length = 0x5000u;
    assert(nusantara_arm64_framebuffer_boot_plan_prepare(
        &handoff, &layout, &window, entries, 2u, &plan) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_INVALID_HANDOFF);
    assert(plan.required_mapping_length == 0u);
    regions[4].length = 0x1000u;
    assert(nusantara_arm64_kernel_va_layout_init(&layout, regions, 5u) ==
        NUSANTARA_ARM64_KERNEL_VA_OK);
    handoff.physical_span.length = 0x6000u;
    assert(nusantara_arm64_framebuffer_boot_plan_prepare(
        &handoff, &layout, &window, entries, 2u, &plan) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_WINDOW_TOO_SMALL);
    return 0;
}
