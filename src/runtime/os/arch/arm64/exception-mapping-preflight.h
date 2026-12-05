/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_EXCEPTION_MAPPING_PREFLIGHT_H
#define NUSANTARA_ARM64_EXCEPTION_MAPPING_PREFLIGHT_H
#include "mmu-activation-preflight.h"
#define NUSANTARA_ARM64_EXCEPTION_VECTOR_ALIGNMENT UINT64_C(2048)
#define NUSANTARA_ARM64_EXCEPTION_VECTOR_BYTES UINT64_C(2048)
typedef enum nusantara_arm64_exception_mapping_status {
 NUSANTARA_ARM64_EXCEPTION_MAPPING_READY=0,
 NUSANTARA_ARM64_EXCEPTION_MAPPING_INVALID_ARGUMENT,
 NUSANTARA_ARM64_EXCEPTION_MAPPING_MISSING_ROLE,
 NUSANTARA_ARM64_EXCEPTION_MAPPING_NOT_COVERED,
 NUSANTARA_ARM64_EXCEPTION_MAPPING_PTE_MISMATCH,
 NUSANTARA_ARM64_EXCEPTION_MAPPING_PERMISSION_MISMATCH
} nusantara_arm64_exception_mapping_status_t;
/* Read-only gate; does not program VBAR_EL1/SP_EL1 or enable the MMU. */
nusantara_arm64_exception_mapping_status_t nusantara_arm64_exception_mapping_preflight(
 const nusantara_arm64_mmu_t *mmu,const nusantara_arm64_boot_identity_plan_t *plan,
 uint64_t vector_base,uint64_t vector_length,uint64_t exception_stack_base,
 uint64_t exception_stack_length,uint64_t transition_base,uint64_t transition_length);
#endif
