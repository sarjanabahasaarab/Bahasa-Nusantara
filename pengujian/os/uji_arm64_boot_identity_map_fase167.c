/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "boot-identity-map.h"
#define REQUIRED (NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE) | \
                  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_STACK) | \
                  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_DTB) | \
                  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_UART) | \
                  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES) | \
                  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA))
static nusantara_arm64_boot_identity_range_t good[6] = {
    {NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE, 0x40080000u, 0x40080000u, 0x200000u, 0u},
    {NUSANTARA_ARM64_BOOT_IDENTITY_STACK, 0x40280000u, 0x40280000u, 0x10000u, 0u},
    {NUSANTARA_ARM64_BOOT_IDENTITY_DTB, 0x40300000u, 0x40300000u, 0x10000u, 0u},
    {NUSANTARA_ARM64_BOOT_IDENTITY_UART, 0x09000000u, 0x09000000u, 0x1000u, 1u},
    {NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES, 0x40310000u, 0x40310000u, 0x20000u, 0u},
    {NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA, 0x40330000u, 0x40330000u, 0x10000u, 0u}
};
int main(void)
{
    nusantara_arm64_boot_identity_plan_t plan;
    nusantara_arm64_boot_identity_range_t bad[6];
    assert(nusantara_arm64_boot_identity_plan_build(good, 6u, REQUIRED, &plan) ==
        NUSANTARA_ARM64_BOOT_IDENTITY_OK);
    assert(plan.count == 6u);
    assert(plan.present_mask == REQUIRED);
    assert(plan.ranges[3].attribute_index == 1u);
    assert(nusantara_arm64_boot_identity_plan_build(good, 5u, REQUIRED, &plan) ==
        NUSANTARA_ARM64_BOOT_IDENTITY_MISSING_REQUIRED_ROLE);
    for (unsigned i = 0u; i < 6u; ++i) bad[i] = good[i];
    bad[1].virtual_base += 0x1000u;
    assert(nusantara_arm64_boot_identity_plan_build(bad, 6u, REQUIRED, &plan) ==
        NUSANTARA_ARM64_BOOT_IDENTITY_NOT_IDENTITY_MAPPED);
    for (unsigned i = 0u; i < 6u; ++i) bad[i] = good[i];
    bad[3].attribute_index = 0u;
    assert(nusantara_arm64_boot_identity_plan_build(bad, 6u, REQUIRED, &plan) ==
        NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ATTRIBUTE);
    for (unsigned i = 0u; i < 6u; ++i) bad[i] = good[i];
    bad[5].physical_base = bad[4].physical_base;
    bad[5].virtual_base = bad[4].virtual_base;
    assert(nusantara_arm64_boot_identity_plan_build(bad, 6u, REQUIRED, &plan) ==
        NUSANTARA_ARM64_BOOT_IDENTITY_OVERLAP);
    for (unsigned i = 0u; i < 6u; ++i) bad[i] = good[i];
    bad[0].physical_base = NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT - 0x1000u;
    bad[0].virtual_base = bad[0].physical_base;
    assert(nusantara_arm64_boot_identity_plan_build(bad, 6u, REQUIRED, &plan) ==
        NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_RANGE);
    assert(nusantara_arm64_boot_identity_plan_build(good, 6u, REQUIRED, 0) ==
        NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ARGUMENT);
    return 0;
}
