/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "boot-identity-map.h"
#include "boot-page-table-identity.h"
#include "boot-identity-apply.h"
#include "exception-mapping-preflight.h"
#include "mmu-transition-preflight.h"
#include "page-table-pool.h"
#define PAGE UINT64_C(4096)
#define POOL_PAGES 128u
_Alignas(4096) static uint8_t table_storage[POOL_PAGES * 4096u];
static uint32_t required_roles(void)
{
    return NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE) |
           NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_STACK) |
           NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_DTB) |
           NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_UART) |
           NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
}
int main(void)
{
    nusantara_arm64_page_table_pool_t pool;
    nusantara_arm64_mmu_t mmu;
    nusantara_arm64_boot_identity_range_t base[4] = {
        { NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE, UINT64_C(0x40000000), UINT64_C(0x40000000), 2u * PAGE, 0u },
        { NUSANTARA_ARM64_BOOT_IDENTITY_STACK, UINT64_C(0x40002000), UINT64_C(0x40002000), PAGE, 0u },
        { NUSANTARA_ARM64_BOOT_IDENTITY_DTB, UINT64_C(0x41000000), UINT64_C(0x41000000), PAGE, 0u },
        { NUSANTARA_ARM64_BOOT_IDENTITY_UART, UINT64_C(0x09000000), UINT64_C(0x09000000), PAGE, 1u }
    };
    nusantara_arm64_boot_identity_plan_t plan;
    uint32_t required = required_roles();
    assert(nusantara_arm64_page_table_pool_init(&pool, table_storage, UINT64_C(0x800000), POOL_PAGES) == NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    assert(nusantara_arm64_page_table_pool_init_mmu(&pool, &mmu) == NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    assert(mmu.root.physical_address == UINT64_C(0x800000));
    assert(pool.pages_used == 1u);
    assert(nusantara_arm64_boot_page_table_identity_plan_build(base, 4u, pool.physical_base, POOL_PAGES, required, &plan) == NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_OK);
    assert(plan.count == 5u);
    assert((plan.present_mask & required) == required);
    assert(plan.ranges[4].physical_base == pool.physical_base);
    assert(plan.ranges[4].length == (uint64_t)POOL_PAGES * PAGE);
    assert(nusantara_arm64_boot_identity_plan_apply(&mmu, &plan) == NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK);
    assert(pool.pages_used > 1u);
    assert(nusantara_arm64_mmu_activation_preflight(&mmu, &plan, mmu.root.physical_address, required) == NUSANTARA_ARM64_MMU_ACTIVATION_READY);
    assert(nusantara_arm64_mmu_transition_preflight(&mmu, &plan, mmu.root.physical_address, required,
        UINT64_C(0x40000000), UINT64_C(2048), UINT64_C(0x40002000), PAGE,
        UINT64_C(0x40001000), PAGE) == NUSANTARA_ARM64_MMU_TRANSITION_READY);
    {
        uint32_t saved = plan.present_mask;
        plan.present_mask &= ~NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_UART);
        assert(nusantara_arm64_mmu_activation_preflight(&mmu, &plan, mmu.root.physical_address, required) == NUSANTARA_ARM64_MMU_ACTIVATION_MISSING_ROLE);
        plan.present_mask = saved;
    }
    assert(nusantara_arm64_mmu_transition_preflight(&mmu, &plan, mmu.root.physical_address, required,
        UINT64_C(0x40000000), UINT64_C(2048), UINT64_C(0x40002000), PAGE,
        UINT64_C(0x42000000), PAGE) == NUSANTARA_ARM64_MMU_TRANSITION_EXCEPTION_NOT_READY);
    /* This contract deliberately never calls mmu_enable_el1(). */
    return 0;
}
