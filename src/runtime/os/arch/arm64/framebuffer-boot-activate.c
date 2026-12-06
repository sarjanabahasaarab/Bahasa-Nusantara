/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-boot-activate.h"
nusantara_arm64_framebuffer_boot_activate_status_t
nusantara_arm64_framebuffer_boot_splash_activate(
    const nusantara_arm64_framebuffer_boot_plan_t *plan,
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_mmu_t *mmu,
    nusantara_arm64_framebuffer_window_mapping_t *result,
    nusantara_arm64_framebuffer_splash_status_t *splash_status)
{
    nusantara_arm64_framebuffer_window_map_status_t map_status;
    if (splash_status != 0)
        *splash_status = NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_ARGUMENT;
    if (plan == 0 || window == 0 || mmu == 0 || result == 0 ||
        splash_status == 0 || plan->required_mapping_length == 0u ||
        plan->physical_span.length != plan->required_mapping_length)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_INVALID_ARGUMENT;
    map_status = nusantara_arm64_framebuffer_window_map(
        window, mmu, &plan->framebuffer, plan->memory_kind, result);
    if (map_status == NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_PARTIAL)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_PARTIAL_MAP;
    if (map_status != NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_MAP_FAILED;
    *splash_status = nusantara_arm64_framebuffer_boot_splash_draw_frame(
        &plan->framebuffer, result, 0u);
    if (*splash_status != NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_SPLASH_FAILED;
    return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_ACTIVATE_OK;
}

nusantara_arm64_framebuffer_splash_status_t
nusantara_arm64_framebuffer_boot_splash_render_frame(
    const nusantara_arm64_framebuffer_boot_plan_t *plan,
    const nusantara_arm64_framebuffer_window_mapping_t *mapping,
    uint32_t frame)
{
    if (plan == 0 || mapping == 0 ||
        plan->required_mapping_length == 0u ||
        plan->physical_span.length != plan->required_mapping_length)
        return NUSANTARA_ARM64_FRAMEBUFFER_SPLASH_INVALID_ARGUMENT;
    return nusantara_arm64_framebuffer_boot_splash_draw_frame(
        &plan->framebuffer, mapping, frame);
}
