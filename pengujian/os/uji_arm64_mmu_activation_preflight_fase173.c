/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "mmu-activation-preflight.h"
#define PAGE 4096u
static uint64_t root[512], pages[16][512], phys[16];
static size_t used;
static int alloc(void *ctx,nusantara_arm64_page_table_t *t)
{
 size_t i;(void)ctx;
 if(t->physical_address){for(i=0;i<used;i++)if(phys[i]==t->physical_address){t->entries=pages[i];return 1;}return 0;}
 if(used==16)return 0;
 phys[used]=UINT64_C(0x801000)+(uint64_t)used*PAGE;t->physical_address=phys[used];t->entries=pages[used];memset(t->entries,0,sizeof pages[0]);used++;return 1;
}
int main(void)
{
 nusantara_arm64_mmu_t mmu;
 nusantara_arm64_boot_identity_plan_t plan;
 nusantara_arm64_boot_identity_range_t r[5];
 uint32_t required=0u;
 size_t i;
 memset(root,0,sizeof root);memset(pages,0,sizeof pages);used=0;
 assert(nusantara_arm64_mmu_init(&mmu,root,UINT64_C(0x800000),alloc,0)==1);
 memset(r,0,sizeof r);
 r[0].role=NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE;r[0].virtual_base=0x40000000;r[0].physical_base=0x40000000;r[0].length=PAGE;r[0].attribute_index=0;
 r[1].role=NUSANTARA_ARM64_BOOT_IDENTITY_STACK;r[1].virtual_base=0x40001000;r[1].physical_base=0x40001000;r[1].length=PAGE;r[1].attribute_index=0;
 r[2].role=NUSANTARA_ARM64_BOOT_IDENTITY_UART;r[2].virtual_base=0x09000000;r[2].physical_base=0x09000000;r[2].length=PAGE;r[2].attribute_index=1;
 r[3].role=NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES;r[3].virtual_base=0x800000;r[3].physical_base=0x800000;r[3].length=16u*PAGE;r[3].attribute_index=0;
 r[4].role=NUSANTARA_ARM64_BOOT_IDENTITY_DTB;r[4].virtual_base=0x41000000;r[4].physical_base=0x41000000;r[4].length=PAGE;r[4].attribute_index=0;
 for(i=0;i<5;i++)required|=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(r[i].role);
 assert(nusantara_arm64_boot_identity_plan_build(r,5,required,&plan)==NUSANTARA_ARM64_BOOT_IDENTITY_OK);
 /* Apply the same role-specific policy used by the production manifest. */
 for(i=0;i<plan.count;i++){
  uint64_t off;
  for(off=0;off<plan.ranges[i].length;off+=PAGE){
   const nusantara_arm64_boot_identity_range_t *x=&plan.ranges[i];
   int ok;
   if(x->attribute_index==1u)
    ok=nusantara_arm64_mmu_map_device_page(&mmu,x->virtual_base+off,x->physical_base+off);
   else
    ok=nusantara_arm64_mmu_map_page(&mmu,x->virtual_base+off,x->physical_base+off,
       x->role==NUSANTARA_ARM64_BOOT_IDENTITY_DTB
        ? NUSANTARA_ARM64_PAGE_KERNEL_RO : NUSANTARA_ARM64_PAGE_KERNEL_RW,
       x->role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE);
   assert(ok==NUSANTARA_ARM64_MMU_OK);
  }
 }
 assert(nusantara_arm64_mmu_activation_preflight(&mmu,&plan,0x800000,required)==NUSANTARA_ARM64_MMU_ACTIVATION_READY);
 assert(nusantara_arm64_mmu_activation_preflight(&mmu,&plan,0x900000,required)==NUSANTARA_ARM64_MMU_ACTIVATION_ROOT_NOT_MAPPED);
 {
  uint32_t saved_mask=plan.present_mask;
  plan.present_mask &= ~NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_UART);
  assert(nusantara_arm64_mmu_activation_preflight(&mmu,&plan,0x800000,required)==NUSANTARA_ARM64_MMU_ACTIVATION_MISSING_ROLE);
  plan.present_mask=saved_mask;
 }
 plan.ranges[0].attribute_index=1;
 assert(nusantara_arm64_mmu_activation_preflight(&mmu,&plan,0x800000,required)==NUSANTARA_ARM64_MMU_ACTIVATION_MAPPING_MISMATCH);
 return 0;
}
