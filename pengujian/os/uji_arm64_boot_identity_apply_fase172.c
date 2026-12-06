/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "boot-identity-apply.h"
#define PAGE 4096u
static uint64_t root[512];
static uint64_t tables[8][512];
static uint64_t physical[8];
static size_t used;
static int allocate_table(void *context,nusantara_arm64_page_table_t *table)
{
    size_t i;
    (void)context;
    if (table->physical_address != 0u) {
        for (i=0u;i<used;++i) if (physical[i]==table->physical_address) {
            table->entries=tables[i]; return 1;
        }
        return 0;
    }
    if (used==8u) return 0;
    physical[used]=UINT64_C(0x800000)+(uint64_t)used*PAGE;
    table->physical_address=physical[used];
    table->entries=tables[used++];
    memset(table->entries,0,sizeof(tables[0]));
    return 1;
}
static void reset(void)
{
    memset(root,0,sizeof(root)); memset(tables,0,sizeof(tables));
    memset(physical,0,sizeof(physical)); used=0u;
}
int main(void)
{
    nusantara_arm64_mmu_t mmu;
    nusantara_arm64_boot_identity_plan_t plan;
    nusantara_arm64_boot_identity_range_t ranges[2];
    uint64_t d;
    reset();
    assert(nusantara_arm64_mmu_init(&mmu,root,UINT64_C(0x400000),
        allocate_table,0)==NUSANTARA_ARM64_MMU_OK);
    memset(&plan,0,sizeof(plan)); memset(ranges,0,sizeof(ranges));
    ranges[0].role=NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE;
    ranges[0].virtual_base=UINT64_C(0x40000000);
    ranges[0].physical_base=UINT64_C(0x40000000);
    ranges[0].length=2u*PAGE; ranges[0].attribute_index=0u;
    ranges[1].role=NUSANTARA_ARM64_BOOT_IDENTITY_UART;
    ranges[1].virtual_base=UINT64_C(0x09000000);
    ranges[1].physical_base=UINT64_C(0x09000000);
    ranges[1].length=PAGE; ranges[1].attribute_index=1u;
    assert(nusantara_arm64_boot_identity_plan_build(ranges,2u,0u,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_OK);
    assert(nusantara_arm64_boot_identity_plan_apply(&mmu,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK);
    d=nusantara_arm64_mmu_lookup_page(&mmu,UINT64_C(0x40000000));
    assert((d&NUSANTARA_ARM64_DESC_VALID)!=0u);
    assert(((d>>2)&7u)==0u);
    /* EL1 may execute the legacy kernel-image mapping; EL0 may not. */
    assert((d&NUSANTARA_ARM64_DESC_PXN)==0u);
    assert((d&NUSANTARA_ARM64_DESC_UXN)!=0u);
    d=nusantara_arm64_mmu_lookup_page(&mmu,UINT64_C(0x09000000));
    assert((d&NUSANTARA_ARM64_DESC_VALID)!=0u);
    assert(((d>>2)&7u)==1u);
    assert((d&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN))==
        (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN));
    assert(nusantara_arm64_boot_identity_plan_apply(&mmu,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_ALREADY_MAPPED);
    plan.ranges[0].attribute_index=1u;
    assert(nusantara_arm64_boot_identity_plan_apply(&mmu,&plan)==
        NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_INVALID_PLAN);
    return 0;
}
