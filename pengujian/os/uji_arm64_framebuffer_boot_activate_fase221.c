/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "framebuffer-boot-activate.h"
static uint8_t pixels[64u * 48u * 4u];
static uint8_t frame_zero[sizeof(pixels)];
static uint8_t frame_five[sizeof(pixels)];
static uint8_t frame_wrap[sizeof(pixels)];
static int map_mode;
int nusantara_arm64_fdt_framebuffer_validate(
    const nusantara_arm64_fdt_framebuffer_t *fb, uint64_t page,
    nusantara_os_memory_extent_t *span)
{
    if (!fb || !span || page != 4096u || fb->byte_length == 0u) return 0;
    span->base = fb->physical_base & ~UINT64_C(4095);
    span->length = (fb->byte_length + 4095u) & ~UINT64_C(4095);
    return 1;
}
nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_map_range_with_kind(
    nusantara_arm64_mmu_t *mmu, const nusantara_arm64_fdt_framebuffer_t *fb,
    nusantara_arm64_framebuffer_memory_kind_t kind, uint64_t va,
    nusantara_arm64_framebuffer_mapping_t *mapping)
{
    (void)mmu;
    assert(kind == NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY);
    mapping->virtual_base = va;
    mapping->pixel_virtual = (uint64_t)(uintptr_t)pixels;
    mapping->physical_base = fb->physical_base;
    mapping->mapped_length = fb->byte_length;
    mapping->byte_length = fb->byte_length;
    mapping->mapped_pages = map_mode == 2 ? 1u : (map_mode == 1 ? 0u : 3u);
    mapping->memory_kind = kind;
    return map_mode == 0 ? NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK :
           NUSANTARA_ARM64_FRAMEBUFFER_MAP_MMU_FAILURE;
}
int main(void)
{
    nusantara_arm64_framebuffer_window_t window;
    nusantara_arm64_framebuffer_window_entry_t entries[2];
    nusantara_arm64_framebuffer_window_mapping_t mapping;
    nusantara_arm64_framebuffer_boot_plan_t plan;
    nusantara_arm64_mmu_t mmu;
    nusantara_arm64_framebuffer_splash_status_t splash;
    memset(&plan, 0, sizeof(plan));
    plan.framebuffer.physical_base = UINT64_C(0x900000);
    plan.framebuffer.byte_length = sizeof(pixels);
    plan.framebuffer.width = 64u;
    plan.framebuffer.height = 48u;
    plan.framebuffer.stride = 64u * 4u;
    plan.framebuffer.format = NUSANTARA_ARM64_FDT_FB_X8R8G8B8;
    plan.memory_kind = NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY;
    plan.physical_span.base = plan.framebuffer.physical_base;
    plan.physical_span.length = sizeof(pixels);
    plan.required_mapping_length = sizeof(pixels);
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400000), UINT64_C(0x20000), entries, 2u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    memset(&mapping, 0, sizeof(mapping));
    memset(pixels, 0, sizeof(pixels));
    map_mode = 0;
    assert(nusantara_arm64_framebuffer_boot_splash_activate(
        &plan, &window, &mmu, &mapping, &splash) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_OK);
    assert(splash == NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    assert(mapping.active == 1 && mapping.lease.generation != 0u);
    assert(pixels[0] != 0u || pixels[1] != 0u || pixels[2] != 0u);
    assert(nusantara_arm64_framebuffer_boot_splash_render_frame(&plan, &mapping, 0u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    memcpy(frame_zero, pixels, sizeof(pixels));
    assert(nusantara_arm64_framebuffer_boot_splash_render_frame(&plan, &mapping, 5u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    memcpy(frame_five, pixels, sizeof(pixels));
    assert(memcmp(frame_zero, frame_five, sizeof(pixels)) != 0);
    assert(nusantara_arm64_framebuffer_boot_splash_render_frame(&plan, &mapping, 44u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK);
    memcpy(frame_wrap, pixels, sizeof(pixels));
    assert(memcmp(frame_zero, frame_wrap, sizeof(pixels)) == 0);
    assert(nusantara_arm64_framebuffer_boot_splash_render_frame(NULL, &mapping, 1u) ==
           NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_ARGUMENT);

    /* A partial PTE install is reported and its lease remains reserved. */
    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400000), UINT64_C(0x20000), entries, 2u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    memset(pixels, 0, sizeof(pixels));
    map_mode = 2;
    assert(nusantara_arm64_framebuffer_boot_splash_activate(
        &plan, &window, &mmu, &mapping, &splash) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_PARTIAL_MAP);
    assert(mapping.active == 1 && mapping.requires_page_table_rebuild == 1);
    assert(pixels[0] == 0u || pixels[1] == 0u || pixels[2] == 0u);

    assert(nusantara_arm64_framebuffer_window_init(
        &window, UINT64_C(0x400000), UINT64_C(0x20000), entries, 2u) ==
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK);
    map_mode = 1;
    assert(nusantara_arm64_framebuffer_boot_splash_activate(
        &plan, &window, &mmu, &mapping, &splash) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_MAP_FAILED);
    assert(mapping.active == 0);
    plan.required_mapping_length = 0u;
    assert(nusantara_arm64_framebuffer_boot_splash_activate(
        &plan, &window, &mmu, &mapping, &splash) ==
        NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_INVALID_ARGUMENT);
    return 0;
}
