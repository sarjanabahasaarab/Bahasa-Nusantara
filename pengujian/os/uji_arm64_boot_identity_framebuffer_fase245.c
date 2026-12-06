/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "boot-identity-framebuffer.h"
#include "boot-identity-apply.h"
#include "mmu-activation-preflight.h"
#include "page-table-pool.h"
#define PAGE 4096u
#define POOL_PAGES 64u
_Alignas(4096) static uint8_t ram_pool_storage[POOL_PAGES*PAGE];
_Alignas(4096) static uint8_t device_pool_storage[POOL_PAGES*PAGE];
static void build_base_plan(nusantara_arm64_boot_identity_plan_t *plan,
    uint64_t pool_base)
{
    nusantara_arm64_boot_identity_range_t ranges[5];
    uint32_t required=0u;
    size_t i;
    memset(ranges,0,sizeof(ranges));
    ranges[0].role=NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT;
    ranges[0].virtual_base=UINT64_C(0x40080000);
    ranges[0].physical_base=UINT64_C(0x40080000);
    ranges[0].length=PAGE;
    ranges[1].role=NUSANTARA_ARM64_BOOT_IDENTITY_STACK;
    ranges[1].virtual_base=UINT64_C(0x40081000);
    ranges[1].physical_base=UINT64_C(0x40081000);
    ranges[1].length=PAGE;
    ranges[2].role=NUSANTARA_ARM64_BOOT_IDENTITY_DTB;
    ranges[2].virtual_base=UINT64_C(0x40300000);
    ranges[2].physical_base=UINT64_C(0x40300000);
    ranges[2].length=PAGE;
    ranges[3].role=NUSANTARA_ARM64_BOOT_IDENTITY_UART;
    ranges[3].virtual_base=UINT64_C(0x09000000);
    ranges[3].physical_base=UINT64_C(0x09000000);
    ranges[3].length=PAGE;
    ranges[3].attribute_index=1u;
    ranges[4].role=NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES;
    ranges[4].virtual_base=pool_base;
    ranges[4].physical_base=pool_base;
    ranges[4].length=(uint64_t)POOL_PAGES*PAGE;
    for(i=0u;i<5u;++i)
        required|=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(ranges[i].role);
    assert(nusantara_arm64_boot_identity_plan_build(ranges,5u,required,plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_OK);
}
static nusantara_arm64_fdt_framebuffer_t make_fb(uint64_t base)
{
    nusantara_arm64_fdt_framebuffer_t fb;
    fb.physical_base=base;
    fb.byte_length=UINT64_C(64)*64u*4u;
    fb.width=64u;fb.height=64u;fb.stride=256u;
    fb.format=NUSANTARA_ARM64_FDT_FB_X8R8G8B8;
    return fb;
}
int main(void)
{
    nusantara_arm64_boot_identity_plan_t plan;
    nusantara_arm64_page_table_pool_t pool;
    nusantara_arm64_mmu_t mmu;
    nusantara_arm64_fdt_framebuffer_t fb;
    uint64_t d;
    build_base_plan(&plan,UINT64_C(0x800000));
    assert(nusantara_arm64_page_table_pool_init(&pool,ram_pool_storage,
        UINT64_C(0x800000),POOL_PAGES)==NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    assert(nusantara_arm64_page_table_pool_init_mmu(&pool,&mmu)==
        NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    fb=make_fb(UINT64_C(0x50000000));
    assert(nusantara_arm64_boot_identity_plan_append_framebuffer(&plan,&fb,
        NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED)==
        NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_OK);
    assert(plan.ranges[plan.count-1u].role==NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER);
    assert(plan.ranges[plan.count-1u].attribute_index==2u);
    assert(nusantara_arm64_boot_identity_plan_apply(&mmu,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK);
    d=nusantara_arm64_mmu_lookup_page(&mmu,fb.physical_base);
    assert(((d>>2)&7u)==2u);
    assert((d&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN))==
        (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN));
    assert((d&(UINT64_C(3)<<6))==0u);
    assert(nusantara_arm64_mmu_activation_preflight(&mmu,&plan,
        mmu.root.physical_address,plan.present_mask)==NUSANTARA_ARM64_MMU_ACTIVATION_READY);

    build_base_plan(&plan,UINT64_C(0x900000));
    assert(nusantara_arm64_page_table_pool_init(&pool,device_pool_storage,
        UINT64_C(0x900000),POOL_PAGES)==NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    assert(nusantara_arm64_page_table_pool_init_mmu(&pool,&mmu)==
        NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
    fb=make_fb(UINT64_C(0x51000000));
    assert(nusantara_arm64_boot_identity_plan_append_framebuffer(&plan,&fb,
        NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY)==
        NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_OK);
    assert(plan.ranges[plan.count-1u].attribute_index==1u);
    assert(nusantara_arm64_boot_identity_plan_apply(&mmu,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK);
    d=nusantara_arm64_mmu_lookup_page(&mmu,fb.physical_base);
    assert(((d>>2)&7u)==1u);
    assert((d&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN))==
        (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN));
    assert(nusantara_arm64_mmu_activation_preflight(&mmu,&plan,
        mmu.root.physical_address,plan.present_mask)==NUSANTARA_ARM64_MMU_ACTIVATION_READY);

    fb.physical_base=UINT64_C(0x40080000);
    assert(nusantara_arm64_boot_identity_plan_append_framebuffer(&plan,&fb,
        NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED)==
        NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_PLAN_ERROR);
    assert(nusantara_arm64_boot_identity_plan_append_framebuffer(&plan,&fb,
        (nusantara_arm64_framebuffer_memory_kind_t)0)==
        NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_INVALID_ARGUMENT);
    fb=make_fb(UINT64_C(0x52000000));fb.byte_length=PAGE;
    assert(nusantara_arm64_boot_identity_plan_append_framebuffer(&plan,&fb,
        NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED)==
        NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_INVALID_DESCRIPTOR);
    return 0;
}
