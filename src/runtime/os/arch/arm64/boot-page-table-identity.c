/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-page-table-identity.h"
static void zero_bytes(void *ptr, size_t size)
{
    unsigned char *p = (unsigned char *)ptr;
    size_t i;
    for (i = 0u; i < size; ++i) p[i] = 0u;
}
nusantara_arm64_boot_page_table_identity_status_t
nusantara_arm64_boot_page_table_identity_plan_build(
    const nusantara_arm64_boot_identity_range_t *base_ranges,
    size_t base_count,
    uint64_t pool_physical_base,
    uint64_t pool_page_count,
    uint32_t required_mask,
    nusantara_arm64_boot_identity_plan_t *plan)
{
    nusantara_arm64_boot_identity_range_t ranges[
        NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES];
    uint64_t length;
    size_t i;
    if (plan != 0) zero_bytes(plan, 0, sizeof(*plan));
    if (plan == 0 || base_ranges == 0 || base_count == 0u ||
        base_count >= NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES ||
        pool_page_count == 0u ||
        pool_page_count > UINT64_MAX / UINT64_C(4096) ||
        (pool_physical_base & UINT64_C(4095)) != 0u)
        return NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_INVALID_ARGUMENT;
    length = pool_page_count * UINT64_C(4096);
    if (pool_physical_base >= NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT ||
        length > NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT - pool_physical_base)
        return NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_INVALID_RANGE;
    for (i = 0u; i < base_count; ++i) {
        if (base_ranges[i].role == NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES)
            return NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_INVALID_ARGUMENT;
        ranges[i] = base_ranges[i];
    }
    ranges[base_count].role = NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES;
    ranges[base_count].virtual_base = pool_physical_base;
    ranges[base_count].physical_base = pool_physical_base;
    ranges[base_count].length = length;
    ranges[base_count].attribute_index = 0u;
    if ((required_mask & NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
            NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES)) == 0u)
        required_mask |= NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
            NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
    if (nusantara_arm64_boot_identity_plan_build(
            ranges, base_count + 1u, required_mask, plan) !=
        NUSANTARA_ARM64_BOOT_IDENTITY_OK) {
        zero_bytes(plan, 0, sizeof(*plan));
        return NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_MANIFEST_ERROR;
    }
    return NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_OK;
}
