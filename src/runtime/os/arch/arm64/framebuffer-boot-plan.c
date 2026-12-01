/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-boot-plan.h"
#include "framebuffer-reservation.h"
nusantara_arm64_framebuffer_boot_plan_status_t
nusantara_arm64_framebuffer_boot_plan_prepare(
    const nusantara_arm64_framebuffer_boot_handoff_t *handoff,
    const nusantara_arm64_kernel_va_layout_t *layout,
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_entry_t *entries,
    size_t capacity,
    nusantara_arm64_framebuffer_boot_plan_t *plan)
{
    nusantara_os_memory_extent_t validated_span;
    nusantara_arm64_kernel_va_status_t layout_status;
    uint64_t window_base = 0u, window_length = 0u;
    if (plan != 0) {
        plan->framebuffer.physical_base = 0u;
        plan->framebuffer.byte_length = 0u;
        plan->framebuffer.width = 0u;
        plan->framebuffer.height = 0u;
        plan->framebuffer.stride = 0u;
        plan->framebuffer.format = 0;
        plan->physical_span.base = 0u;
        plan->physical_span.length = 0u;
        plan->memory_kind = 0;
        plan->virtual_window_base = 0u;
        plan->virtual_window_length = 0u;
        plan->required_mapping_length = 0u;
    }
    if (handoff == 0 || layout == 0 || window == 0 || entries == 0 ||
        capacity == 0u || plan == 0)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_INVALID_ARGUMENT;
    if (handoff->state == NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_ABSENT;
    if (handoff->state != NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID ||
        (handoff->memory_kind != NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED &&
         handoff->memory_kind != NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY) ||
        !nusantara_arm64_fdt_framebuffer_validate(
            &handoff->framebuffer, NUSANTARA_ARM64_PAGE_SIZE, &validated_span) ||
        validated_span.base != handoff->physical_span.base ||
        validated_span.length != handoff->physical_span.length ||
        validated_span.length == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_INVALID_HANDOFF;
    layout_status = nusantara_arm64_kernel_va_framebuffer_window(
        layout, &window_base, &window_length);
    if (layout_status != NUSANTARA_ARM64_KERNEL_VA_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_INVALID_LAYOUT;
    if (validated_span.length > window_length)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_WINDOW_TOO_SMALL;
    if (nusantara_arm64_framebuffer_window_bind_layout(
            layout, window, entries, capacity) !=
        NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_BIND_OK)
        return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_WINDOW_ERROR;
    plan->framebuffer = handoff->framebuffer;
    plan->physical_span = validated_span;
    plan->memory_kind = handoff->memory_kind;
    plan->virtual_window_base = window_base;
    plan->virtual_window_length = window_length;
    plan->required_mapping_length = validated_span.length;
    return NUSANTARA_ARM64_FRAMEBUFFER_BOOT_PLAN_READY;
}
