/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-identity-apply.h"
static int plan_valid(const nusantara_arm64_boot_identity_plan_t *plan)
{
    size_t i, j;
    if (plan == 0 || plan->count == 0u ||
        plan->count > NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES)
        return 0;
    for (i = 0u; i < plan->count; ++i) {
        const nusantara_arm64_boot_identity_range_t *r = &plan->ranges[i];
        if (r->role < NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE ||
            r->role >= NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_COUNT ||
            r->length == 0u ||
            (r->virtual_base & (NUSANTARA_ARM64_PAGE_SIZE - 1u)) != 0u ||
            (r->physical_base & (NUSANTARA_ARM64_PAGE_SIZE - 1u)) != 0u ||
            (r->length & (NUSANTARA_ARM64_PAGE_SIZE - 1u)) != 0u ||
            r->virtual_base != r->physical_base ||
            r->virtual_base >= NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT ||
            r->length > NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT-r->virtual_base ||
            r->physical_base >= NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT ||
            r->length > NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT-r->physical_base ||
            r->attribute_index > 2u)
            return 0;
        if ((r->role == NUSANTARA_ARM64_BOOT_IDENTITY_UART &&
             r->attribute_index != 1u) ||
            (r->role == NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER &&
             r->attribute_index != 1u && r->attribute_index != 2u) ||
            (r->role != NUSANTARA_ARM64_BOOT_IDENTITY_UART &&
             r->role != NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER &&
             r->attribute_index != 0u))
            return 0;
        for (j = 0u; j < i; ++j) {
            const nusantara_arm64_boot_identity_range_t *p = &plan->ranges[j];
            if (r->role == p->role ||
                (r->virtual_base < p->virtual_base+p->length &&
                 p->virtual_base < r->virtual_base+r->length))
                return 0;
        }
    }
    return 1;
}
static int role_read_only(nusantara_arm64_boot_identity_role_t role)
{
    return role == NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT ||
           role == NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_RODATA ||
           role == NUSANTARA_ARM64_BOOT_IDENTITY_DTB;
}
static int role_executable(nusantara_arm64_boot_identity_role_t role)
{
    return role == NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE ||
           role == NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT;
}
nusantara_arm64_boot_identity_apply_status_t
nusantara_arm64_boot_identity_plan_apply(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_boot_identity_plan_t *plan)
{
    size_t i;
    if (mmu == 0 || mmu->root.entries == 0 || plan == 0)
        return NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_INVALID_ARGUMENT;
    if (!plan_valid(plan))
        return NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_INVALID_PLAN;
    /* Preflight all leaf addresses before mutating any mapping. */
    for (i = 0u; i < plan->count; ++i) {
        const nusantara_arm64_boot_identity_range_t *r = &plan->ranges[i];
        uint64_t offset;
        for (offset = 0u; offset < r->length; offset += NUSANTARA_ARM64_PAGE_SIZE) {
            if (nusantara_arm64_mmu_lookup_page(mmu,r->virtual_base+offset) != 0u)
                return NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_ALREADY_MAPPED;
        }
    }
    for (i = 0u; i < plan->count; ++i) {
        const nusantara_arm64_boot_identity_range_t *r = &plan->ranges[i];
        uint64_t offset;
        for (offset = 0u; offset < r->length; offset += NUSANTARA_ARM64_PAGE_SIZE) {
            int ok;
            if (r->role == NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER &&
                r->attribute_index == 2u) {
                ok = nusantara_arm64_mmu_map_framebuffer_page(
                    mmu,r->virtual_base+offset,r->physical_base+offset);
            } else if (r->role == NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER &&
                       r->attribute_index == 1u) {
                ok = nusantara_arm64_mmu_map_framebuffer_device_page(
                    mmu,r->virtual_base+offset,r->physical_base+offset);
            } else if (r->attribute_index == 1u) {
                ok = nusantara_arm64_mmu_map_device_page(
                    mmu,r->virtual_base+offset,r->physical_base+offset);
            } else {
                nusantara_arm64_page_access_t access = role_read_only(r->role)
                    ? NUSANTARA_ARM64_PAGE_KERNEL_RO
                    : NUSANTARA_ARM64_PAGE_KERNEL_RW;
                ok = nusantara_arm64_mmu_map_page(mmu,
                    r->virtual_base+offset,r->physical_base+offset,
                    access,role_executable(r->role));
            }
            if (ok != NUSANTARA_ARM64_MMU_OK)
                return NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_MAP_FAILED;
        }
    }
    return NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK;
}
