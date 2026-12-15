/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_H
#define NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_H
#include "boot-identity-map.h"
#include "boot-identity-linker-layout.h"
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
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INCOMPLETE_PLAN,
 NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_LINKER_LAYOUT
} nusantara_arm64_boot_identity_sources_status_t;
/* Emits only source-backed mappings. Physical containment in the image does
 * not count as explicit stack/BSS coverage: those ranges need their own
 * permission-safe mappings. Page tables, PMM metadata, and FDT workspace
 * remain missing until separately mapped and validated. */
/* This routine validates source ranges only; it does not allocate memory,
 * write PTEs, or enable the MMU. */
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build(
 const nusantara_arm64_boot_identity_sources_t *sources,
 nusantara_arm64_boot_identity_sources_result_t *result);
/* Adds a real contiguous page-table pool to the source manifest. Other
 * missing roles (stack, PMM metadata, FDT workspace) remain missing, so this
 * function correctly returns INCOMPLETE_PLAN until those mappings exist. */
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build_complete(
 const nusantara_arm64_boot_identity_sources_t *sources,
 uint64_t page_table_pool_physical_base,
 uint64_t page_table_pool_page_count,
 nusantara_arm64_boot_identity_sources_result_t *result);
/* Builds a source-backed W^X manifest from page-aligned linker sections,
 * then appends the live DTB and UART. Static PMM/FDT workspaces are covered
 * by the BSS range; the page-table pool remains missing until reserved.
 * This routine never writes PTEs or enables the MMU. */
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build_linker(
 const nusantara_arm64_boot_identity_sources_t *sources,
 const nusantara_arm64_boot_identity_linker_layout_t *layout,
 nusantara_arm64_boot_identity_sources_result_t *result);
/* Adds a caller-supplied, reserved contiguous page-table pool. The caller
 * must obtain this range from PMM and keep it alive for the root/tables. */
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build_linker_complete(
 const nusantara_arm64_boot_identity_sources_t *sources,
 const nusantara_arm64_boot_identity_linker_layout_t *layout,
 uint64_t page_table_pool_physical_base,
 uint64_t page_table_pool_page_count,
 nusantara_arm64_boot_identity_sources_result_t *result);
#endif
