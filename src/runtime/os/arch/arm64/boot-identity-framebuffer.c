/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-identity-framebuffer.h"
#include "mmu.h"
nusantara_arm64_boot_identity_framebuffer_status_t
nusantara_arm64_boot_identity_plan_append_framebuffer(
    nusantara_arm64_boot_identity_plan_t *plan,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_arm64_framebuffer_memory_kind_t memory_kind)
{
    nusantara_arm64_boot_identity_range_t ranges[NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES];
    nusantara_arm64_boot_identity_plan_t candidate;
    nusantara_os_memory_extent_t span;
    uint32_t required;
    size_t i,count;
    uint8_t attribute_index;
    if(plan==0||framebuffer==0||plan->count==0u||
       plan->count>NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES)
        return NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_INVALID_ARGUMENT;
    if(memory_kind==NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED)
        attribute_index=2u;
    else if(memory_kind==NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY)
        attribute_index=1u;
    else
        return NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_INVALID_ARGUMENT;
    if(!nusantara_arm64_fdt_framebuffer_validate(framebuffer,
        NUSANTARA_ARM64_PAGE_SIZE,&span))
        return NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_INVALID_DESCRIPTOR;
    count=plan->count;
    if(count>=NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES)
        return NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_PLAN_ERROR;
    for(i=0u;i<count;++i)ranges[i]=plan->ranges[i];
    ranges[count].role=NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER;
    ranges[count].virtual_base=span.base;
    ranges[count].physical_base=span.base;
    ranges[count].length=span.length;
    ranges[count].attribute_index=attribute_index;
    ++count;
    required=plan->present_mask|
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER);
    if(nusantara_arm64_boot_identity_plan_build(ranges,count,required,&candidate)!=
       NUSANTARA_ARM64_BOOT_IDENTITY_OK)
        return NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_PLAN_ERROR;
    *plan=candidate;
    return NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_OK;
}
