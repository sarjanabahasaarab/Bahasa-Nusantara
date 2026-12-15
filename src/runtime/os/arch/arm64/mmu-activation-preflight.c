/* SPDX-License-Identifier: Apache-2.0 */
#include "mmu-activation-preflight.h"
static const nusantara_arm64_boot_identity_range_t *find_role(
    const nusantara_arm64_boot_identity_plan_t *plan,
    nusantara_arm64_boot_identity_role_t role)
{
    size_t i;
    for (i=0u;i<plan->count;++i)
        if (plan->ranges[i].role==role) return &plan->ranges[i];
    return 0;
}
static int role_executable(nusantara_arm64_boot_identity_role_t role)
{
    return role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE ||
           role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT;
}
static int role_read_only(nusantara_arm64_boot_identity_role_t role)
{
    return role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT ||
           role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_RODATA ||
           role==NUSANTARA_ARM64_BOOT_IDENTITY_DTB;
}
nusantara_arm64_mmu_activation_status_t
nusantara_arm64_mmu_activation_preflight(
    const nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_boot_identity_plan_t *plan,
    uint64_t root_physical,
    uint32_t required_mask)
{
    size_t i;
    const nusantara_arm64_boot_identity_range_t *tables;
    if (mmu==0 || mmu->root.entries==0 || plan==0 ||
        plan->count==0u || plan->count>NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES ||
        (root_physical&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u ||
        root_physical>=NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT)
        return NUSANTARA_ARM64_MMU_ACTIVATION_INVALID_ARGUMENT;
    if ((plan->present_mask&required_mask)!=required_mask)
        return NUSANTARA_ARM64_MMU_ACTIVATION_MISSING_ROLE;
    tables=find_role(plan,NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
    if (tables==0 || root_physical<tables->physical_base ||
        root_physical-tables->physical_base>tables->length ||
        tables->length-(root_physical-tables->physical_base)<NUSANTARA_ARM64_PAGE_SIZE)
        return NUSANTARA_ARM64_MMU_ACTIVATION_ROOT_NOT_MAPPED;
    for (i=0u;i<plan->count;++i) {
        const nusantara_arm64_boot_identity_range_t *r=&plan->ranges[i];
        uint64_t offset;
        if (r->length==0u || r->virtual_base!=r->physical_base ||
            (r->virtual_base&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u ||
            (r->physical_base&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u ||
            (r->length&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u ||
            r->attribute_index>2u ||
            (r->role==NUSANTARA_ARM64_BOOT_IDENTITY_UART&&r->attribute_index!=1u) ||
            (r->role==NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER&&
             r->attribute_index!=1u&&r->attribute_index!=2u) ||
            (r->role!=NUSANTARA_ARM64_BOOT_IDENTITY_UART&&
             r->role!=NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER&&
             r->attribute_index!=0u) ||
            r->virtual_base>=NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT ||
            r->length>NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT-r->virtual_base ||
            r->physical_base>=NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT ||
            r->length>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT-r->physical_base)
            return NUSANTARA_ARM64_MMU_ACTIVATION_INVALID_ARGUMENT;
        for (offset=0u;offset<r->length;offset+=NUSANTARA_ARM64_PAGE_SIZE) {
            uint64_t d=nusantara_arm64_mmu_lookup_page(mmu,r->virtual_base+offset);
            uint64_t pa=d&NUSANTARA_ARM64_PA_MASK;
            unsigned attr=(unsigned)((d>>2)&7u);
            uint64_t xn=d&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN);
            uint64_t expected_xn=role_executable(r->role)
                ? NUSANTARA_ARM64_DESC_UXN
                : (NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN);
            uint64_t ap=d&(UINT64_C(3)<<6);
            uint64_t expected_ap=role_read_only(r->role)
                ? (UINT64_C(2)<<6) : 0u;
            if ((d&NUSANTARA_ARM64_DESC_VALID)==0u ||
                pa!=r->physical_base+offset || attr!=r->attribute_index)
                return NUSANTARA_ARM64_MMU_ACTIVATION_MAPPING_MISMATCH;
            if (xn!=expected_xn || ap!=expected_ap)
                return NUSANTARA_ARM64_MMU_ACTIVATION_PERMISSION_MISMATCH;
        }
    }
    return NUSANTARA_ARM64_MMU_ACTIVATION_READY;
}
