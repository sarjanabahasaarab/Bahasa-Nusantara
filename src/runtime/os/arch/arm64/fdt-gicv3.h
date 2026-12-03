/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_GICV3_H
#define NUSANTARA_ARM64_FDT_GICV3_H
#include <stddef.h>
#include <stdint.h>

typedef struct nusantara_arm64_fdt_gicv3_region {
    uint64_t base;
    uint64_t length;
} nusantara_arm64_fdt_gicv3_region_t;

typedef struct nusantara_arm64_fdt_gicv3 {
    uint64_t distributor_base;
    uint64_t distributor_length;
    size_t redistributor_count;
} nusantara_arm64_fdt_gicv3_t;

typedef enum nusantara_arm64_fdt_gicv3_result {
    NUSANTARA_ARM64_FDT_GICV3_INVALID = -1,
    NUSANTARA_ARM64_FDT_GICV3_NOT_FOUND = 0,
    NUSANTARA_ARM64_FDT_GICV3_VALID = 1
} nusantara_arm64_fdt_gicv3_result_t;

/* Parse one enabled arm,gic-v3 node. Caller supplies bounded storage for all
 * GICR regions. reg-names, when present, must identify GICD and each GICR.
 * Without reg-names, tuple 0 is GICD and remaining tuples are GICR.
 * This discovers physical extents only; it does not map or access MMIO.
 */
nusantara_arm64_fdt_gicv3_result_t nusantara_arm64_fdt_probe_gicv3(
    const void *blob, size_t available_bytes,
    nusantara_arm64_fdt_gicv3_region_t *redistributors,
    size_t redistributor_capacity, nusantara_arm64_fdt_gicv3_t *result);
#endif
