/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "boot-identity-sources.h"
int main(void)
{
 nusantara_arm64_boot_identity_sources_t s={
  UINT64_C(0x40080000),UINT64_C(0x00100000),
  UINT64_C(0x40170000),UINT64_C(0x00004000),
  UINT64_C(0x40300008),UINT64_C(0x00001800)};
 nusantara_arm64_boot_identity_sources_result_t r;
 uint32_t explicit_roles=
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_DTB)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_UART);
 uint32_t still_missing=
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_STACK)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_FDT_WORKSPACE);
 assert(nusantara_arm64_boot_identity_sources_build(&s,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK);
 assert(r.identity_plan.count==3u);
 assert(r.covered_roles_mask==explicit_roles);
 assert(r.missing_roles_mask==(still_missing|NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES)));
 assert(nusantara_arm64_boot_identity_sources_build_complete(
  &s,UINT64_C(0x40500000),32u,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INCOMPLETE_PLAN);
 assert(r.identity_plan.count==4u);
 assert((r.identity_plan.present_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES))!=0u);
 assert((r.covered_roles_mask&explicit_roles)==explicit_roles);
 assert((r.covered_roles_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES))!=0u);
 assert(r.missing_roles_mask==still_missing);
 assert(r.identity_plan.ranges[3].role==NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 assert(r.identity_plan.ranges[3].virtual_base==UINT64_C(0x40500000));
 assert(r.identity_plan.ranges[3].physical_base==UINT64_C(0x40500000));
 assert(r.identity_plan.ranges[3].length==32u*UINT64_C(4096));
 assert(r.identity_plan.ranges[3].attribute_index==0u);
 assert(nusantara_arm64_boot_identity_sources_build_complete(
  &s,UINT64_C(0x40090000),32u,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL);
 assert(nusantara_arm64_boot_identity_sources_build_complete(
  &s,UINT64_C(0x40500000),0u,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL);
 assert(nusantara_arm64_boot_identity_sources_build_complete(
  &s,UINT64_MAX-UINT64_C(4095),2u,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL);
 s.stack_base=UINT64_C(0x40200000);
 assert(nusantara_arm64_boot_identity_sources_build_complete(
  &s,UINT64_C(0x40500000),32u,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_STACK);
 return 0;
}
