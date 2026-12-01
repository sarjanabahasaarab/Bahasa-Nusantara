/* SPDX-License-Identifier: Apache-2.0 */
#include "kernel-va-layout.h"
static void clear_layout(nusantara_arm64_kernel_va_layout_t *layout)
{
    size_t i;
    if (layout == 0) return;
    layout->valid = 0;
    for (i = 0u; i < NUSANTARA_ARM64_KERNEL_VA_REGION_COUNT; ++i) {
        layout->regions[i].kind = NUSANTARA_ARM64_KERNEL_VA_IMAGE;
        layout->regions[i].base = 0u;
        layout->regions[i].length = 0u;
    }
}
static int valid_kind(nusantara_arm64_kernel_va_region_kind_t kind)
{
    return kind >= NUSANTARA_ARM64_KERNEL_VA_IMAGE &&
           kind <= NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW;
}
static int overlaps(uint64_t a, uint64_t a_length,
                    uint64_t b, uint64_t b_length)
{
    return a < b + b_length && b < a + a_length;
}
nusantara_arm64_kernel_va_status_t nusantara_arm64_kernel_va_layout_init(
    nusantara_arm64_kernel_va_layout_t *layout,
    const nusantara_arm64_kernel_va_region_t *regions,
    size_t region_count)
{
    unsigned int seen = 0u;
    size_t i, j;
    clear_layout(layout);
    if (layout == 0 || regions == 0 ||
        region_count != NUSANTARA_ARM64_KERNEL_VA_REGION_COUNT)
        return NUSANTARA_ARM64_KERNEL_VA_INVALID_ARGUMENT;
    for (i = 0u; i < region_count; ++i) {
        const nusantara_arm64_kernel_va_region_t *r = &regions[i];
        unsigned int bit;
        if (!valid_kind(r->kind))
            return NUSANTARA_ARM64_KERNEL_VA_INVALID_ARGUMENT;
        bit = 1u << (unsigned int)r->kind;
        if ((seen & bit) != 0u)
            return NUSANTARA_ARM64_KERNEL_VA_MISSING_REGION;
        seen |= bit;
        if (r->length == 0u ||
            (r->base & (NUSANTARA_ARM64_KERNEL_VA_PAGE_SIZE - 1u)) != 0u ||
            (r->length & (NUSANTARA_ARM64_KERNEL_VA_PAGE_SIZE - 1u)) != 0u ||
            r->base >= NUSANTARA_ARM64_KERNEL_VA_LIMIT ||
            r->length > NUSANTARA_ARM64_KERNEL_VA_LIMIT - r->base)
            return NUSANTARA_ARM64_KERNEL_VA_INVALID_RANGE;
        for (j = 0u; j < i; ++j) {
            if (overlaps(r->base, r->length,
                         regions[j].base, regions[j].length))
                return NUSANTARA_ARM64_KERNEL_VA_OVERLAP;
        }
    }
    if (seen != ((1u << NUSANTARA_ARM64_KERNEL_VA_REGION_COUNT) - 1u))
        return NUSANTARA_ARM64_KERNEL_VA_MISSING_REGION;
    for (i = 0u; i < region_count; ++i)
        layout->regions[(unsigned int)regions[i].kind] = regions[i];
    layout->valid = 1;
    return NUSANTARA_ARM64_KERNEL_VA_OK;
}
nusantara_arm64_kernel_va_status_t nusantara_arm64_kernel_va_framebuffer_window(
    const nusantara_arm64_kernel_va_layout_t *layout,
    uint64_t *base, uint64_t *length)
{
    if (base != 0) *base = 0u;
    if (length != 0) *length = 0u;
    if (layout == 0 || base == 0 || length == 0)
        return NUSANTARA_ARM64_KERNEL_VA_INVALID_ARGUMENT;
    if (!layout->valid)
        return NUSANTARA_ARM64_KERNEL_VA_INVALID_ARGUMENT;
    *base = layout->regions[NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW].base;
    *length = layout->regions[NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW].length;
    return NUSANTARA_ARM64_KERNEL_VA_OK;
}
