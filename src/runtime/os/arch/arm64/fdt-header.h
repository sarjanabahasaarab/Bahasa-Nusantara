/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_HEADER_H
#define NUSANTARA_ARM64_FDT_HEADER_H

#include <stddef.h>
#include <stdint.h>

typedef enum nusantara_arm64_fdt_status {
    NUSANTARA_ARM64_FDT_OK = 0,
    NUSANTARA_ARM64_FDT_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FDT_BAD_MAGIC,
    NUSANTARA_ARM64_FDT_BAD_VERSION,
    NUSANTARA_ARM64_FDT_INVALID_LAYOUT,
    NUSANTARA_ARM64_FDT_TRUNCATED
} nusantara_arm64_fdt_status_t;

/* Validate a flattened-device-tree blob without dereferencing outside
 * available_bytes. This validates the v17 header and terminated reserve map;
 * it does not parse nodes or claim that RAM has been discovered.
 */
nusantara_arm64_fdt_status_t nusantara_arm64_fdt_validate_header(
    const void *blob, size_t available_bytes, uint32_t *total_size);

#endif
