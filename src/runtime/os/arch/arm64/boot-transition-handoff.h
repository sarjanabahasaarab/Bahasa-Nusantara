/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_TRANSITION_HANDOFF_H
#define NUSANTARA_ARM64_BOOT_TRANSITION_HANDOFF_H
#include "mmu-transition-preflight.h"
#define NUSANTARA_ARM64_BOOT_TRANSITION_HANDOFF_MAGIC UINT64_C(0x4e55534152414254)
typedef struct nusantara_arm64_boot_transition_handoff {
 uint64_t magic,root_physical,vector_base,vector_length;
 uint64_t exception_stack_base,exception_stack_length,exception_stack_top;
 uint64_t transition_base,transition_length;
} nusantara_arm64_boot_transition_handoff_t;
typedef enum nusantara_arm64_boot_transition_handoff_status {
 NUSANTARA_ARM64_BOOT_HANDOFF_READY=0,
 NUSANTARA_ARM64_BOOT_HANDOFF_INVALID_ARGUMENT,
 NUSANTARA_ARM64_BOOT_HANDOFF_PREFLIGHT_FAILED
} nusantara_arm64_boot_transition_handoff_status_t;
/* Creates a validated, immutable-by-convention handoff record for assembly.
 * It performs no privileged instruction, stack switch, VBAR write or MMU enable. */
nusantara_arm64_boot_transition_handoff_status_t
nusantara_arm64_boot_transition_handoff_prepare(
 const nusantara_arm64_mmu_t *mmu,const nusantara_arm64_boot_identity_plan_t *plan,
 uint64_t root_physical,uint32_t required_role_mask,
 uint64_t vector_base,uint64_t vector_length,
 uint64_t stack_base,uint64_t stack_length,
 uint64_t transition_base,uint64_t transition_length,
 nusantara_arm64_boot_transition_handoff_t *handoff);
int nusantara_arm64_boot_transition_handoff_valid(
 const nusantara_arm64_boot_transition_handoff_t *handoff);
#endif
