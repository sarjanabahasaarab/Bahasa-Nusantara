/* SPDX-License-Identifier: Apache-2.0 */
#include "mmu-transition-preflight.h"
#include "mmu-activation-preflight.h"
nusantara_arm64_mmu_transition_status_t nusantara_arm64_mmu_transition_preflight(
 const nusantara_arm64_mmu_t *mmu,const nusantara_arm64_boot_identity_plan_t *plan,
 uint64_t root_physical,uint32_t required_role_mask,
 uint64_t vector_base,uint64_t vector_length,
 uint64_t exception_stack_base,uint64_t exception_stack_length,
 uint64_t transition_base,uint64_t transition_length)
{
 nusantara_arm64_mmu_activation_status_t memory_status;
 nusantara_arm64_exception_mapping_status_t exception_status;
 if(mmu==0||plan==0||mmu->root.entries==0||root_physical==0u||required_role_mask==0u)
  return NUSANTARA_ARM64_MMU_TRANSITION_INVALID_ARGUMENT;
 if(mmu->root.physical_address!=root_physical)
  return NUSANTARA_ARM64_MMU_TRANSITION_ROOT_MISMATCH;
 memory_status=nusantara_arm64_mmu_activation_preflight(mmu,plan,root_physical,required_role_mask);
 if(memory_status!=NUSANTARA_ARM64_MMU_ACTIVATION_READY)
  return NUSANTARA_ARM64_MMU_TRANSITION_MEMORY_NOT_READY;
 exception_status=nusantara_arm64_exception_mapping_preflight(mmu,plan,vector_base,vector_length,
  exception_stack_base,exception_stack_length,transition_base,transition_length);
 if(exception_status!=NUSANTARA_ARM64_EXCEPTION_MAPPING_READY)
  return NUSANTARA_ARM64_MMU_TRANSITION_EXCEPTION_NOT_READY;
 return NUSANTARA_ARM64_MMU_TRANSITION_READY;
}
