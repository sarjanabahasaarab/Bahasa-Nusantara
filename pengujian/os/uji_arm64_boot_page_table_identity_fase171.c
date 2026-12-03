/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "boot-page-table-identity.h"
int main(void)
{
    nusantara_arm64_boot_identity_range_t base[3] = {
        { NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE,
          UINT64_C(0x40000000), UINT64_C(0x40000000),
          UINT64_C(0x200000), 0u },
        { NUSANTARA_ARM64_BOOT_IDENTITY_STACK,
          UINT64_C(0x40200000), UINT64_C(0x40200000),
          UINT64_C(0x10000), 0u },
        { NUSANTARA_ARM64_BOOT_IDENTITY_UART,
          UINT64_C(0x09000000), UINT64_C(0x09000000),
          UINT64_C(0x1000), 1u }
    };
    nusantara_arm64_boot_identity_plan_t plan;
    uint32_t required =
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
            NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE) |
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
            NUSANTARA_ARM64_BOOT_IDENTITY_STACK) |
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
            NUSANTARA_ARM64_BOOT_IDENTITY_UART);
    assert(nusantara_arm64_boot_page_table_identity_plan_build(
        base, 3u, UINT64_C(0x41000000), 16u, required, &plan) ==
        NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_OK);
    assert(plan.count == 4u);
    assert((plan.present_mask & NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
        NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES)) != 0u);
    assert(plan.ranges[3].virtual_base == UINT64_C(0x41000000));
    assert(plan.ranges[3].physical_base == UINT64_C(0x41000000));
    assert(plan.ranges[3].length == (UINT64_C(16) * UINT64_C(4096)));
    assert(plan.ranges[3].attribute_index == 0u);

    /* Collision with an existing identity region is rejected and output cleared. */
    assert(nusantara_arm64_boot_page_table_identity_plan_build(
        base, 3u, UINT64_C(0x40001000), 2u, required, &plan) ==
        NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_MANIFEST_ERROR);
    assert(plan.count == 0u);

    assert(nusantara_arm64_boot_page_table_identity_plan_build(
        base, 3u, UINT64_C(0xfffffff000), 2u, required, &plan) ==
        NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_INVALID_RANGE);
    assert(plan.count == 0u);

    assert(nusantara_arm64_boot_page_table_identity_plan_build(
        base, 3u, UINT64_C(0x41000000), 0u, required, &plan) ==
        NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_INVALID_ARGUMENT);
    return 0;
}
