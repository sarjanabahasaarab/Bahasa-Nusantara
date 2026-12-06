/* SPDX-License-Identifier: Apache-2.0 */
#include "exception-mapping-preflight.h"
static const nusantara_arm64_boot_identity_range_t *find_role(const nusantara_arm64_boot_identity_plan_t *p,nusantara_arm64_boot_identity_role_t role)
{ size_t i; for(i=0u;i<p->count;++i) if(p->ranges[i].role==role)return &p->ranges[i]; return 0; }
static int contained(uint64_t b,uint64_t n,const nusantara_arm64_boot_identity_range_t *r)
{ if(r==0||n==0u||b<r->virtual_base||b-r->virtual_base>r->length)return 0; return n<=r->length-(b-r->virtual_base); }
static nusantara_arm64_exception_mapping_status_t verify(const nusantara_arm64_mmu_t *m,uint64_t b,uint64_t n,int executable)
{
 uint64_t o;
 if(n==0u||(b&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u||(n&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u||b>=NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT||n>NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT-b)return NUSANTARA_ARM64_EXCEPTION_MAPPING_INVALID_ARGUMENT;
 for(o=0u;o<n;o+=NUSANTARA_ARM64_PAGE_SIZE){
  uint64_t d=nusantara_arm64_mmu_lookup_page(m,b+o),pa=d&NUSANTARA_ARM64_PA_MASK;
  uint64_t xn=d&(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN);
  uint64_t expected=executable?NUSANTARA_ARM64_DESC_UXN:(NUSANTARA_ARM64_DESC_PXN|NUSANTARA_ARM64_DESC_UXN);
  if((d&NUSANTARA_ARM64_DESC_VALID)==0u||pa!=b+o||((d>>2)&7u)!=0u)return NUSANTARA_ARM64_EXCEPTION_MAPPING_PTE_MISMATCH;
  if(xn!=expected)return NUSANTARA_ARM64_EXCEPTION_MAPPING_PERMISSION_MISMATCH;
 }
 return NUSANTARA_ARM64_EXCEPTION_MAPPING_READY;
}
nusantara_arm64_exception_mapping_status_t nusantara_arm64_exception_mapping_preflight(
 const nusantara_arm64_mmu_t *mmu,const nusantara_arm64_boot_identity_plan_t *plan,
 uint64_t vb,uint64_t vl,uint64_t sb,uint64_t sl,uint64_t tb,uint64_t tl)
{
 const nusantara_arm64_boot_identity_range_t *kernel,*stack;
 const uint32_t stack_needed=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_STACK);
 const uint32_t kernel_image=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE);
 const uint32_t kernel_text=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT);
 nusantara_arm64_exception_mapping_status_t s;
 if(mmu==0||mmu->root.entries==0||plan==0||plan->count==0u||plan->count>NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES)return NUSANTARA_ARM64_EXCEPTION_MAPPING_INVALID_ARGUMENT;
 if((plan->present_mask&stack_needed)==0u||
    (plan->present_mask&(kernel_image|kernel_text))==0u)
  return NUSANTARA_ARM64_EXCEPTION_MAPPING_MISSING_ROLE;
 if((vb&(NUSANTARA_ARM64_EXCEPTION_VECTOR_ALIGNMENT-1u))!=0u||vl!=NUSANTARA_ARM64_EXCEPTION_VECTOR_BYTES||
    (sb&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u||sl==0u||(sl&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u||
    sb>UINT64_MAX-sl||((sb+sl)&UINT64_C(15))!=0u||
    (tb&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u||tl==0u||(tl&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u)
  return NUSANTARA_ARM64_EXCEPTION_MAPPING_INVALID_ARGUMENT;
 kernel=find_role(plan,NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT);
 if(kernel==0)kernel=find_role(plan,NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE);
 stack=find_role(plan,NUSANTARA_ARM64_BOOT_IDENTITY_STACK);
 if(!contained(vb,vl,kernel)||!contained(tb,tl,kernel)||!contained(sb,sl,stack))return NUSANTARA_ARM64_EXCEPTION_MAPPING_NOT_COVERED;
 s=verify(mmu,vb&~(NUSANTARA_ARM64_PAGE_SIZE-1u),((vb&(NUSANTARA_ARM64_PAGE_SIZE-1u))+vl+NUSANTARA_ARM64_PAGE_SIZE-1u)&~(uint64_t)(NUSANTARA_ARM64_PAGE_SIZE-1u),1);
 if(s!=NUSANTARA_ARM64_EXCEPTION_MAPPING_READY)return s;
 s=verify(mmu,sb,sl,0); if(s!=NUSANTARA_ARM64_EXCEPTION_MAPPING_READY)return s;
 return verify(mmu,tb,tl,1);
}
