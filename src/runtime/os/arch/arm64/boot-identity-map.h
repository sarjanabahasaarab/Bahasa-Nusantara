/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_IDENTITY_MAP_H
#define NUSANTARA_ARM64_BOOT_IDENTITY_MAP_H
#include <stddef.h>
#include <stdint.h>
#define NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES 16u
#define NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT (UINT64_C(1) << 40)
#define NUSANTARA_ARM64_BOOT_IDENTITY_VA_LIMIT (UINT64_C(1) << 48)
typedef enum nusantara_arm64_boot_identity_role {
    NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE = 0,
    NUSANTARA_ARM64_BOOT_IDENTITY_STACK,
    NUSANTARA_ARM64_BOOT_IDENTITY_DTB,
    NUSANTARA_ARM64_BOOT_IDENTITY_UART,
    NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES,
    NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA,
    NUSANTARA_ARM64_BOOT_IDENTITY_FDT_WORKSPACE,
    NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT,
    NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_RODATA,
    NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_DATA,
    NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_BSS,
    NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_COUNT
} nusantara_arm64_boot_identity_role_t;
#define NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(role) (UINT32_C(1) << (role))
typedef struct nusantara_arm64_boot_identity_range {
    nusantara_arm64_boot_identity_role_t role;
    uint64_t virtual_base;
    uint64_t physical_base;
    uint64_t length;
    uint8_t attribute_index;
} nusantara_arm64_boot_identity_range_t;
typedef struct nusantara_arm64_boot_identity_plan {
    size_t count;
    uint32_t present_mask;
    nusantara_arm64_boot_identity_range_t ranges[NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES];
} nusantara_arm64_boot_identity_plan_t;
typedef enum nusantara_arm64_boot_identity_status {
    NUSANTARA_ARM64_BOOT_IDENTITY_OK = 0,
    NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ARGUMENT,
    NUSANTARA_ARM64_BOOT_IDENTITY_TOO_MANY_RANGES,
    NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ROLE,
    NUSANTARA_ARM64_BOOT_IDENTITY_DUPLICATE_ROLE,
    NUSANTARA_ARM64_BOOT_IDENTITY_MISSING_REQUIRED_ROLE,
    NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_RANGE,
    NUSANTARA_ARM64_BOOT_IDENTITY_NOT_IDENTITY_MAPPED,
    NUSANTARA_ARM64_BOOT_IDENTITY_INVALID_ATTRIBUTE,
    NUSANTARA_ARM64_BOOT_IDENTITY_OVERLAP
} nusantara_arm64_boot_identity_status_t;
/*
 * Build a validated identity-map manifest. Every supplied region must be
 * page-aligned, wholly inside the 40-bit physical range selected by TCR,
 * below the 48-bit TTBR0 VA limit, and non-overlapping. UART uses MAIR
 * AttrIdx 1 (Device-nGnRE); normal RAM uses AttrIdx 0 (Normal-WBWA).
 * This routine does not allocate page tables, write PTEs, or enable MMU.
 */
nusantara_arm64_boot_identity_status_t
nusantara_arm64_boot_identity_plan_build(
    const nusantara_arm64_boot_identity_range_t *ranges,
    size_t count,
    uint32_t required_mask,
    nusantara_arm64_boot_identity_plan_t *plan);
#endif
