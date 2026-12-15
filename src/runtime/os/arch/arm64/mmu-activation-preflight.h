/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_MMU_ACTIVATION_PREFLIGHT_H
#define NUSANTARA_ARM64_MMU_ACTIVATION_PREFLIGHT_H
#include "boot-identity-map.h"
#include "mmu.h"
typedef enum nusantara_arm64_mmu_activation_status {
    NUSANTARA_ARM64_MMU_ACTIVATION_READY = 0,
    NUSANTARA_ARM64_MMU_ACTIVATION_INVALID_ARGUMENT,
    NUSANTARA_ARM64_MMU_ACTIVATION_MISSING_ROLE,
    NUSANTARA_ARM64_MMU_ACTIVATION_ROOT_NOT_MAPPED,
    NUSANTARA_ARM64_MMU_ACTIVATION_MAPPING_MISMATCH,
    NUSANTARA_ARM64_MMU_ACTIVATION_PERMISSION_MISMATCH
} nusantara_arm64_mmu_activation_status_t;
/* Read-only gate before the caller invokes mmu_enable_el1().
 * Verifies required roles, root-page-table identity coverage, every leaf PA,
 * AttrIdx and execute-never policy. It does not touch system registers or
 * enable translation. Caller must additionally guarantee vector, exception,
 * DMA, and all post-enable device accesses are covered by the manifest. */
nusantara_arm64_mmu_activation_status_t
nusantara_arm64_mmu_activation_preflight(
    const nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_boot_identity_plan_t *plan,
    uint64_t root_physical,
    uint32_t required_mask);
#endif
