/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_MMU_TRANSITION_PREFLIGHT_H
#define NUSANTARA_ARM64_MMU_TRANSITION_PREFLIGHT_H
#include "exception-mapping-preflight.h"
typedef enum nusantara_arm64_mmu_transition_status {
 NUSANTARA_ARM64_MMU_TRANSITION_READY=0,
 NUSANTARA_ARM64_MMU_TRANSITION_INVALID_ARGUMENT,
 NUSANTARA_ARM64_MMU_TRANSITION_ROOT_MISMATCH,
 NUSANTARA_ARM64_MMU_TRANSITION_MEMORY_NOT_READY,
 NUSANTARA_ARM64_MMU_TRANSITION_EXCEPTION_NOT_READY
} nusantara_arm64_mmu_transition_status_t;
/* Read-only aggregate gate; does not write system registers or enable MMU. */
nusantara_arm64_mmu_transition_status_t nusantara_arm64_mmu_transition_preflight(
 const nusantara_arm64_mmu_t *mmu,const nusantara_arm64_boot_identity_plan_t *plan,
 uint64_t root_physical,uint32_t required_role_mask,
 uint64_t vector_base,uint64_t vector_length,
 uint64_t exception_stack_base,uint64_t exception_stack_length,
 uint64_t transition_base,uint64_t transition_length);
#endif
