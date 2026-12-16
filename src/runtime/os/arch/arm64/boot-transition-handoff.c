/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-transition-handoff.h"
nusantara_arm64_boot_transition_handoff_status_t
nusantara_arm64_boot_transition_handoff_prepare(
 const nusantara_arm64_mmu_t *mmu,const nusantara_arm64_boot_identity_plan_t *plan,
 uint64_t root_physical,uint32_t required_role_mask,
 uint64_t vector_base,uint64_t vector_length,
 uint64_t stack_base,uint64_t stack_length,
 uint64_t transition_base,uint64_t transition_length,
 nusantara_arm64_boot_transition_handoff_t *handoff)
{
 nusantara_arm64_mmu_transition_status_t status;
 uint64_t stack_top;
 if(handoff==0)return NUSANTARA_ARM64_BOOT_HANDOFF_INVALID_ARGUMENT;
 handoff->magic=0u;
 handoff->root_physical=0u;
 handoff->vector_base=0u;
 handoff->vector_length=0u;
 handoff->exception_stack_base=0u;
 handoff->exception_stack_length=0u;
 handoff->exception_stack_top=0u;
 handoff->transition_base=0u;
 handoff->transition_length=0u;
 if(mmu==0||plan==0||root_physical==0u||stack_length==0u||
    stack_base>UINT64_MAX-stack_length)
  return NUSANTARA_ARM64_BOOT_HANDOFF_INVALID_ARGUMENT;
 stack_top=stack_base+stack_length;
 if((stack_top&UINT64_C(15))!=0u)
  return NUSANTARA_ARM64_BOOT_HANDOFF_INVALID_ARGUMENT;
 status=nusantara_arm64_mmu_transition_preflight(mmu,plan,root_physical,
  required_role_mask,vector_base,vector_length,stack_base,stack_length,
  transition_base,transition_length);
 if(status!=NUSANTARA_ARM64_MMU_TRANSITION_READY)
  return NUSANTARA_ARM64_BOOT_HANDOFF_PREFLIGHT_FAILED;
 handoff->root_physical=root_physical;
 handoff->vector_base=vector_base;
 handoff->vector_length=vector_length;
 handoff->exception_stack_base=stack_base;
 handoff->exception_stack_length=stack_length;
 handoff->exception_stack_top=stack_top;
 handoff->transition_base=transition_base;
 handoff->transition_length=transition_length;
 handoff->magic=NUSANTARA_ARM64_BOOT_TRANSITION_HANDOFF_MAGIC;
 return NUSANTARA_ARM64_BOOT_HANDOFF_READY;
}
int nusantara_arm64_boot_transition_handoff_valid(
 const nusantara_arm64_boot_transition_handoff_t *h)
{
 if(h==0||h->magic!=NUSANTARA_ARM64_BOOT_TRANSITION_HANDOFF_MAGIC||
    h->root_physical==0u||h->vector_length!=NUSANTARA_ARM64_EXCEPTION_VECTOR_BYTES||
    (h->vector_base&(NUSANTARA_ARM64_EXCEPTION_VECTOR_ALIGNMENT-1u))!=0u||
    h->exception_stack_length==0u||h->exception_stack_base>UINT64_MAX-h->exception_stack_length||
    h->exception_stack_top!=h->exception_stack_base+h->exception_stack_length||
    (h->exception_stack_top&UINT64_C(15))!=0u||h->transition_length==0u)
  return 0;
 return 1;
}
