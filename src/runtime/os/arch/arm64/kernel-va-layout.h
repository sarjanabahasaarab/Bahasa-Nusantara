/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_KERNEL_VA_LAYOUT_H
#define NUSANTARA_ARM64_KERNEL_VA_LAYOUT_H
#include <stddef.h>
#include <stdint.h>
#define NUSANTARA_ARM64_KERNEL_VA_PAGE_SIZE UINT64_C(4096)
#define NUSANTARA_ARM64_KERNEL_VA_LIMIT (UINT64_C(1) << 48)
#define NUSANTARA_ARM64_KERNEL_VA_REGION_COUNT 5u
typedef enum nusantara_arm64_kernel_va_region_kind {
    NUSANTARA_ARM64_KERNEL_VA_IMAGE = 0,
    NUSANTARA_ARM64_KERNEL_VA_STACK = 1,
    NUSANTARA_ARM64_KERNEL_VA_HEAP = 2,
    NUSANTARA_ARM64_KERNEL_VA_PAGE_TABLES = 3,
    NUSANTARA_ARM64_KERNEL_VA_FRAMEBUFFER_WINDOW = 4
} nusantara_arm64_kernel_va_region_kind_t;
typedef struct nusantara_arm64_kernel_va_region {
    nusantara_arm64_kernel_va_region_kind_t kind;
    uint64_t base;
    uint64_t length;
} nusantara_arm64_kernel_va_region_t;
typedef enum nusantara_arm64_kernel_va_status {
    NUSANTARA_ARM64_KERNEL_VA_OK = 0,
    NUSANTARA_ARM64_KERNEL_VA_INVALID_ARGUMENT,
    NUSANTARA_ARM64_KERNEL_VA_INVALID_RANGE,
    NUSANTARA_ARM64_KERNEL_VA_OVERLAP,
    NUSANTARA_ARM64_KERNEL_VA_MISSING_REGION
} nusantara_arm64_kernel_va_status_t;
typedef struct nusantara_arm64_kernel_va_layout {
    nusantara_arm64_kernel_va_region_t regions[NUSANTARA_ARM64_KERNEL_VA_REGION_COUNT];
    int valid;
} nusantara_arm64_kernel_va_layout_t;
/*
 * Validate and copy the complete kernel virtual-address reservation plan.
 * Every region must be non-empty, 4 KiB aligned, below the 48-bit VA limit,
 * present exactly once, and disjoint from every other region.
 * Addresses are supplied by the platform/linker; this API chooses none.
 */
nusantara_arm64_kernel_va_status_t nusantara_arm64_kernel_va_layout_init(
    nusantara_arm64_kernel_va_layout_t *layout,
    const nusantara_arm64_kernel_va_region_t *regions,
    size_t region_count);
/* Return the framebuffer VA window only after the whole layout is valid. */
nusantara_arm64_kernel_va_status_t nusantara_arm64_kernel_va_framebuffer_window(
    const nusantara_arm64_kernel_va_layout_t *layout,
    uint64_t *base, uint64_t *length);
#endif
