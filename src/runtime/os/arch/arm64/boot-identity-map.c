/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-identity-map.h"
static void zero_bytes(void *ptr, size_t size)
{
    unsigned char *p = (unsigned char *)ptr;
    size_t i;
    for (i = 0u; i < size; ++i) p[i] = 0u;
}
static int range_end(uint64_t base, uint64_t length, uint64_t *end)
{
    if (length == 0u || base > UINT64_MAX - length) return 0;
    *end = base + length;
    return 1;
}
static int overlaps(uint64_t a, uint64_t alen, uint64_t b, uint64_t blen)
{
    uint64_t ae, be;
    if (!range_end(a, alen, &ae) || !range_end(b, blen, &be)) return 1;
    return a < be && b < ae;
}
nusantara_arm64_boot_identity_status_t
nusantara_arm64_boot_identity_plan_build(
    const nusantara_arm64_boot_identity_range_t *ranges,
    size_t count,
    uint32_t required_mask,
    nusantara_arm64_boot_identity_plan_t *plan)
{
    nusantara_arm64_boot_identity_plan_t candidate;
    uint32_t valid_mask =
        (UINT32_C(1) << NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_COUNT) - 1u;
    size_t i, j;
    if (plan == 0) return NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ARGUMENT;
    zero_bytes(plan, sizeof(*plan));
    if (ranges == 0 || count == 0u || (required_mask & ~valid_mask) != 0u)
        return NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ARGUMENT;
    if (count > NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES)
        return NUSANTARA_ARM64_BOOT_IDENTITY_TOO_MANY_RANGES;
    zero_bytes(&candidate, sizeof(candidate));
    for (i = 0u; i < count; ++i) {
        const nusantara_arm64_boot_identity_range_t *r = &ranges[i];
        uint64_t physical_end, virtual_end;
        uint32_t bit;
        if (r->role < NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE ||
            r->role >= NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_COUNT)
            return NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ROLE;
        bit = NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(r->role);
        if ((candidate.present_mask & bit) != 0u)
            return NUSANTARA_ARM64_BOOT_IDENTITY_DUPLICATE_ROLE;
        if (r->length == 0u ||
            (r->virtual_base & UINT64_C(4095)) != 0u ||
            (r->physical_base & UINT64_C(4095)) != 0u ||
            (r->length & UINT64_C(4095)) != 0u ||
            !range_end(r->physical_base, r->length, &physical_end) ||
            !range_end(r->virtual_base, r->length, &virtual_end) ||
            physical_end > NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT ||
            virtual_end > NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT)
            return NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_RANGE;
        if (r->virtual_base != r->physical_base)
            return NUSANTARA_ARM64_BOOT_IDENTITY_NOT_IDENTITY_MAPPED;
        if (r->attribute_index > 2u ||
            (r->role == NUSANTARA_ARM64_BOOT_IDENTITY_UART &&
             r->attribute_index != 1u) ||
            (r->role != NUSANTARA_ARM64_BOOT_IDENTITY_UART &&
             r->attribute_index != 0u))
            return NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ATTRIBUTE;
        for (j = 0u; j < i; ++j) {
            if (overlaps(r->physical_base, r->length,
                         ranges[j].physical_base, ranges[j].length) ||
                overlaps(r->virtual_base, r->length,
                         ranges[j].virtual_base, ranges[j].length))
                return NUSANTARA_ARM64_BOOT_IDENTITY_OVERLAP;
        }
        candidate.ranges[i] = *r;
        candidate.present_mask |= bit;
    }
    if ((candidate.present_mask & required_mask) != required_mask)
        return NUSANTARA_ARM64_BOOT_IDENTITY_MISSING_REQUIRED_ROLE;
    candidate.count = count;
    *plan = candidate;
    return NUSANTARA_ARM64_BOOT_IDENTITY_OK;
}
