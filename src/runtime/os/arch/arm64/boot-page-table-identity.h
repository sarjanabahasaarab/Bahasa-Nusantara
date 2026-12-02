/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_H
#define NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_H
#include <stddef.h>
#include <stdint.h>
#include "boot-identity-map.h"
typedef enum nusantara_arm64_boot_page_table_identity_status {
    NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_OK = 0,
    NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_INVALID_ARGUMENT,
    NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_INVALID_RANGE,
    NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_MANIFEST_ERROR
} nusantara_arm64_boot_page_table_identity_status_t;
/* Add the PMM-owned page-table pool as an identity-mapped Normal-WBWA range.
 * Input ranges must not already contain the PAGE_TABLES role. The output is
 * cleared on failure. This builds a manifest only; it does not write PTEs. */
nusantara_arm64_boot_page_table_identity_status_t
nusantara_arm64_boot_page_table_identity_plan_build(
    const nusantara_arm64_boot_identity_range_t *base_ranges,
    size_t base_count,
    uint64_t pool_physical_base,
    uint64_t pool_page_count,
    uint32_t required_mask,
    nusantara_arm64_boot_identity_plan_t *plan);
#endif
