/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "boot-identity-sources.h"
#define PAGE UINT64_C(4096)
int main(void)
{
    nusantara_arm64_boot_identity_linker_layout_t layout={
        UINT64_C(0x40080000),2u*PAGE,
        UINT64_C(0x40082000),PAGE,
        UINT64_C(0x40083000),PAGE,
        UINT64_C(0x40084000),4u*PAGE,
        UINT64_C(0x40088000),2u*PAGE
    };
    nusantara_arm64_boot_identity_sources_t sources={
        UINT64_C(0x40080000),UINT64_C(0x0000a000),
        UINT64_C(0x40084000),UINT64_C(0x00004000),
        UINT64_C(0x40300008),UINT64_C(0x00001800)
    };
    nusantara_arm64_boot_identity_sources_result_t result;
    uint32_t expected_missing=
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
    assert(nusantara_arm64_boot_identity_sources_build_linker(
        &sources,&layout,&result)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK);
    assert(result.identity_plan.count==7u);
    assert(result.identity_plan.ranges[0].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT);
    assert(result.identity_plan.ranges[1].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_RODATA);
    assert(result.identity_plan.ranges[2].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_DATA);
    assert(result.identity_plan.ranges[3].role==NUSANTARA_ARM64_BOOT_IDENTITY_STACK);
    assert(result.identity_plan.ranges[4].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_BSS);
    assert(result.identity_plan.ranges[5].role==NUSANTARA_ARM64_BOOT_IDENTITY_DTB);
    assert(result.identity_plan.ranges[5].physical_base==UINT64_C(0x40300000));
    assert(result.identity_plan.ranges[5].length==2u*PAGE);
    assert(result.identity_plan.ranges[6].role==NUSANTARA_ARM64_BOOT_IDENTITY_UART);
    assert((result.covered_roles_mask&result.identity_plan.present_mask)==
        result.identity_plan.present_mask);
    assert(result.missing_roles_mask==expected_missing);
    assert((result.covered_roles_mask&
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA))!=0u);
    assert((result.covered_roles_mask&
        NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_FDT_WORKSPACE))!=0u);
    assert(nusantara_arm64_boot_identity_sources_build_linker_complete(
        &sources,&layout,UINT64_C(0x800000),16u,&result)==
        NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK);
    assert(result.missing_roles_mask==0u);
    assert(result.identity_plan.count==8u);
    assert(result.identity_plan.ranges[7].role==NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
    assert(result.identity_plan.ranges[7].length==16u*PAGE);
    assert(nusantara_arm64_boot_identity_sources_build_linker_complete(
        &sources,&layout,UINT64_C(0x800001),16u,&result)==
        NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL);
    sources.stack_base+=PAGE;
    assert(nusantara_arm64_boot_identity_sources_build_linker(
        &sources,&layout,&result)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_STACK);
    sources.stack_base=layout.stack_base;
    sources.dtb_base=UINT64_MAX-UINT64_C(0x7ff);
    sources.dtb_length=PAGE;
    assert(nusantara_arm64_boot_identity_sources_build_linker(
        &sources,&layout,&result)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_DTB);
    sources.dtb_base=UINT64_C(0x40088000);
    sources.dtb_length=PAGE;
    assert(nusantara_arm64_boot_identity_sources_build_linker(
        &sources,&layout,&result)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_PLAN_ERROR);
    sources.dtb_base=UINT64_C(0x40300008);
    sources.dtb_length=UINT64_C(0x1800);
    layout.text_base+=1u;
    assert(nusantara_arm64_boot_identity_sources_build_linker(
        &sources,&layout,&result)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_LINKER_LAYOUT);
    assert(nusantara_arm64_boot_identity_sources_build_linker(
        NULL,&layout,&result)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_ARGUMENT);
    return 0;
}
