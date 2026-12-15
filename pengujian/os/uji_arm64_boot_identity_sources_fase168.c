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
 assert(nusantara_arm64_boot_identity_sources_build(&s,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK);
 assert(r.identity_plan.count==3u);
 assert(r.identity_plan.ranges[0].role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE);
 assert(r.identity_plan.ranges[1].role==NUSANTARA_ARM64_BOOT_IDENTITY_DTB);
 assert(r.identity_plan.ranges[1].physical_base==UINT64_C(0x40300000));
 assert(r.identity_plan.ranges[1].length==UINT64_C(0x2000));
 assert(r.identity_plan.ranges[2].role==NUSANTARA_ARM64_BOOT_IDENTITY_UART);
 assert((r.covered_roles_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_STACK))==0u);
 assert((r.covered_roles_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA))==0u);
 assert((r.missing_roles_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_STACK))!=0u);
 assert((r.missing_roles_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES))!=0u);
 assert((r.missing_roles_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA))!=0u);
 assert((r.missing_roles_mask&NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_FDT_WORKSPACE))!=0u);
 s.stack_base=UINT64_C(0x40200000);
 assert(nusantara_arm64_boot_identity_sources_build(&s,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_STACK);
 s.stack_base=UINT64_C(0x40170000);
 s.dtb_base=UINT64_MAX-UINT64_C(0x7ff);s.dtb_length=UINT64_C(0x1000);
 assert(nusantara_arm64_boot_identity_sources_build(&s,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_DTB);
 s.dtb_base=UINT64_C(0x40090000);s.dtb_length=UINT64_C(0x1000);
 assert(nusantara_arm64_boot_identity_sources_build(&s,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OVERLAP);
 assert(nusantara_arm64_boot_identity_sources_build(0,&r)==NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_ARGUMENT);
 return 0;
}
