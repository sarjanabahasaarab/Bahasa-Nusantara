/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_MEMORY_H
#define NUSANTARA_ARM64_FDT_MEMORY_H
#include <stddef.h>
#include <stdint.h>
#include "../../memory/physical-frame-allocator.h"

typedef struct nusantara_arm64_fdt_memory_result {
    size_t memory_count;
    size_t reserved_count;
} nusantara_arm64_fdt_memory_result_t;

/* Extract /memory reg extents and direct /reserved-memory child reg ranges.
 * Caller supplies bounded output arrays. No allocation or PMM mutation occurs.
 * Only 1- or 2-cell address/size encodings are accepted.
 */
int nusantara_arm64_fdt_extract_memory(
    const void *blob, size_t available_bytes,
    nusantara_os_memory_extent_t *memory, size_t memory_capacity,
    nusantara_os_memory_extent_t *reserved, size_t reserved_capacity,
    nusantara_arm64_fdt_memory_result_t *result);
#endif
