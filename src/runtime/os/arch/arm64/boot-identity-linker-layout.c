/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-identity-linker-layout.h"
static int range_valid(uint64_t base,uint64_t length)
{
    return length!=0u && (base&UINT64_C(4095))==0u &&
        (length&UINT64_C(4095))==0u &&
        base<NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT &&
        length<=NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT-base;
}
nusantara_arm64_boot_identity_linker_status_t
nusantara_arm64_boot_identity_linker_plan_build(
    const nusantara_arm64_boot_identity_linker_layout_t *layout,
    nusantara_arm64_boot_identity_plan_t *plan)
{
    nusantara_arm64_boot_identity_range_t ranges[5];
    const uint64_t bases[5]={layout?layout->text_base:0u,
        layout?layout->rodata_base:0u,layout?layout->data_base:0u,
        layout?layout->stack_base:0u,layout?layout->bss_base:0u};
    const uint64_t lengths[5]={layout?layout->text_length:0u,
        layout?layout->rodata_length:0u,layout?layout->data_length:0u,
        layout?layout->stack_length:0u,layout?layout->bss_length:0u};
    const nusantara_arm64_boot_identity_role_t roles[5]={
        NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT,
        NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_RODATA,
        NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_DATA,
        NUSANTARA_ARM64_BOOT_IDENTITY_STACK,
        NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_BSS};
    uint32_t required=0u;
    size_t i,count=0u;
    uint64_t previous_end=0u;
    if(plan!=0){plan->count=0u;plan->present_mask=0u;}
    if(layout==0||plan==0)return NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_ARGUMENT;
    for(i=0u;i<5u;++i){
        uint64_t end;
        if(lengths[i]==0u){
            if(i==0u||i==3u)return NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_RANGE;
            continue;
        }
        if(!range_valid(bases[i],lengths[i]))
            return NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_RANGE;
        end=bases[i]+lengths[i];
        if(count!=0u&&bases[i]<previous_end)
            return NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_ORDER;
        previous_end=end;
        ranges[count].role=roles[i];
        ranges[count].virtual_base=bases[i];
        ranges[count].physical_base=bases[i];
        ranges[count].length=lengths[i];
        ranges[count].attribute_index=0u;
        required|=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(roles[i]);
        ++count;
    }
    if(nusantara_arm64_boot_identity_plan_build(ranges,count,required,plan)!=
       NUSANTARA_ARM64_BOOT_IDENTITY_OK)
        return NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_PLAN_ERROR;
    return NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_OK;
}
