/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_H
#define NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_H
#include "boot-identity-map.h"
#include "mmu.h"
typedef enum nusantara_arm64_boot_identity_apply_status {
    NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_OK = 0,
    NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_INVALID_ARGUMENT,
    NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_INVALID_PLAN,
    NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_UNSUPPORTED_ATTRIBUTE,
    NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_ALREADY_MAPPED,
    NUSANTARA_ARM64_BOOT_IDENTITY_APPLY_MAP_FAILED
} nusantara_arm64_boot_identity_apply_status_t;
/* Applies an already validated identity manifest using 4 KiB EL1 leaf PTEs.
 * All target leaves are preflighted as unmapped before the first write.
 * If page-table allocation fails during application, earlier PTEs may remain;
 * the caller must discard/rebuild the root before retrying. Does not install
 * TTBR0, change MAIR/TCR/SCTLR, or enable the MMU. */
nusantara_arm64_boot_identity_apply_status_t
nusantara_arm64_boot_identity_plan_apply(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_boot_identity_plan_t *plan);
#endif
