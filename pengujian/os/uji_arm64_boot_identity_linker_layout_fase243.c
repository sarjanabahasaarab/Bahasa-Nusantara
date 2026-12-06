/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "boot-identity-linker-layout.h"
#include "boot-identity-apply.h"
#include "mmu-activation-preflight.h"
#include "page-table-pool.h"
#define PAGE UINT64_C(4096)
#define POOL_PAGES 64u
_Alignas(4096) static uint8_t table_storage[POOL_PAGES*4096u];
int main(void)
{
    nusantara_arm64_boot_identity_linker_layout_t layout={
        UINT64_C(0x40080000),2u*PAGE,
        UINT64_C(0x40082000),PAGE,
        UINT64_C(0x40083000),PAGE,
        UINT64_C(0x40084000),4u*PAGE,
        UINT64_C(0x40088000),2u*PAGE
    };
    nusantara_arm64_boot_identity_plan_t plan;
    nusantara_arm64_boot_identity_range_t ranges[6];
    nusantara_arm64_page_table_pool_t pool;
    nusantara_arm64_mmu_t mmu;
    uint64_t text,rodata,data,stack,bss;
    uint32_t required;
    size_t i;
    assert(nusantara_arm64_boot_identity_linker_plan_build(&layout,&plan)==
           NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_OK);
    assert(plan.count==5u);
    assert(plan.ranges[0].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT);
    assert(plan.ranges[1].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_RODATA);
    assert(plan.ranges[2].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_DATA);
    assert(plan.ranges[3].role==NUSANTARA_ARM64_BOOT_IDENTITY_STACK);
    assert(plan.ranges[4].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_BSS);
    assert(nusantara_arm64_page_table_pool_init(&pool,table_storage,
        UINT64_C(0x800000),POOL_PAGES)==NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    assert(nusantara_arm64_page_table_pool_init_mmu(&pool,&mmu)==
        NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    for(i=0u;i<plan.count;++i)ranges[i]=plan.ranges[i];
    ranges[5].role=NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES;
    ranges[5].virtual_base=pool.physical_base;
    ranges[5].physical_base=pool.physical_base;
    ranges[5].length=(uint64_t)POOL_PAGES*PAGE;
    ranges[5].attribute_index=0u;
    required=plan.present_mask|
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
    assert(nusantara_arm64_boot_identity_plan_build(ranges,6u,required,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_OK);
    assert(nusantara_arm64_boot_identity_plan_apply(&mmu,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK);
    text=nusantara_arm64_mmu_lookup_page(&mmu,layout.text_base);
    rodata=nusantara_arm64_mmu_lookup_page(&mmu,layout.rodata_base);
    data=nusantara_arm64_mmu_lookup_page(&mmu,layout.data_base);
    stack=nusantara_arm64_mmu_lookup_page(&mmu,layout.stack_base);
    bss=nusantara_arm64_mmu_lookup_page(&mmu,layout.bss_base);
    assert((text&NUSANTARA_ARM64_DESC_VALID)!=0u);
    assert((text&NUSANTARA_ARM64_DESC_PXN)==0u);
    assert((text&NUSANTARA_ARM64_DESC_UXN)!=0u);
    assert((text&(UINT64_C(3)<<6))==(UINT64_C(2)<<6));
    assert((rodata&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN))==
        (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN));
    assert((rodata&(UINT64_C(3)<<6))==(UINT64_C(2)<<6));
    assert((data&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN))==
        (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN));
    assert((data&(UINT64_C(3)<<6))==0u);
    assert((stack&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN))==
        (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN));
    assert((stack&(UINT64_C(3)<<6))==0u);
    assert((bss&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN))==
        (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN));
    assert((bss&(UINT64_C(3)<<6))==0u);
    assert(nusantara_arm64_mmu_activation_preflight(&mmu,&plan,
        mmu.root.physical_address,required)==NUSANTARA_ARM64_MMU_ACTIVATION_READY);
    layout.rodata_base=layout.text_base+PAGE; /* overlap */
    assert(nusantara_arm64_boot_identity_linker_plan_build(&layout,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_ORDER);
    layout.rodata_base=UINT64_C(0x40082000);
    layout.text_base=UINT64_C(0x40080001);
    assert(nusantara_arm64_boot_identity_linker_plan_build(&layout,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_RANGE);
    layout.text_base=UINT64_C(0x40080000);
    layout.rodata_length=0u; /* Empty optional section is omitted. */
    assert(nusantara_arm64_boot_identity_linker_plan_build(&layout,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_OK);
    assert(plan.count==4u);
    return 0;
}
