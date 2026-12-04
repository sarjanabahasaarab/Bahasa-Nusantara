/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_H
#define NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_H
#include "boot-identity-map.h"
#define NUSANTARA_ARM64_BOOT_UART_BASE UINT64_C(0x09000000)
#define NUSANTARA_ARM64_BOOT_UART_LENGTH UINT64_C(0x1000)
typedef struct nusantara_arm64_boot_identity_sources {
 uint64_t image_base, image_length, stack_base, stack_length, dtb_base, dtb_length;
} nusantara_arm64_boot_identity_sources_t;
typedef struct nusantara_arm64_boot_identity_sources_result {
 nusantara_arm64_boot_identity_plan_t identity_plan;
 uint32_t covered_roles_mask, missing_roles_mask;
} nusantara_arm64_boot_identity_sources_result_t;
typedef enum nusantara_arm64_boot_identity_sources_status {
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK = 0,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_ARGUMENT,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_IMAGE,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_STACK,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_DTB,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OVERLAP,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_PLAN_ERROR,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INCOMPLETE_PLAN
} nusantara_arm64_boot_identity_sources_status_t;
/* Emits only source-backed mappings. Stack and BSS workspaces are covered
 * by the kernel-image range, so they are reported as covered roles rather
 * than emitted as overlapping duplicate mappings. Page-table storage stays
 * explicitly missing until its real physical allocation is supplied. */
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build(
 const nusantara_arm64_boot_identity_sources_t *sources,
 nusantara_arm64_boot_identity_sources_result_t *result);
/* Completes the source-backed manifest with a real contiguous page-table
 * pool returned by the PMM allocator. The pool is identity mapped as Normal
 * WBWA and must not overlap image, DTB, or UART ranges. This function only
 * builds/validates the manifest; it does not allocate memory, write PTEs,
 * or enable the MMU. */
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build_complete(
 const nusantara_arm64_boot_identity_sources_t *sources,
 uint64_t page_table_pool_physical_base,
 uint64_t page_table_pool_page_count,
 nusantara_arm64_boot_identity_sources_result_t *result);
#endif
