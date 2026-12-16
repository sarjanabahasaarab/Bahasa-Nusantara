/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_PMM_H
#define NUSANTARA_ARM64_FRAMEBUFFER_PMM_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-framebuffer.h"

typedef enum nusantara_arm64_framebuffer_memory_kind {
    NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED = 1,
    NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY = 2
} nusantara_arm64_framebuffer_memory_kind_t;

typedef enum nusantara_arm64_framebuffer_pmm_status {
    NUSANTARA_ARM64_FRAMEBUFFER_PMM_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_PMM_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_PMM_INVALID_EXTENT,
    NUSANTARA_ARM64_FRAMEBUFFER_PMM_PARTIAL_RAM_OVERLAP,
    NUSANTARA_ARM64_FRAMEBUFFER_PMM_AMBIGUOUS_RAM,
    NUSANTARA_ARM64_FRAMEBUFFER_PMM_CAPACITY,
    NUSANTARA_ARM64_FRAMEBUFFER_PMM_RESERVATION_ERROR
} nusantara_arm64_framebuffer_pmm_status_t;

/* Classify the page-rounded framebuffer extent against decoded FDT RAM.
 * RAM-backed extents are appended for PMM bootstrap. Fully non-RAM ranges
 * are classified as device memory and are deliberately NOT added to PMM.
 * Partial overlap, malformed RAM extents, and ambiguous containment fail
 * without mutating the caller's reservation array, count, or kind output.
 */
nusantara_arm64_framebuffer_pmm_status_t
nusantara_arm64_framebuffer_pmm_prepare(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    uint64_t page_size,
    const nusantara_os_memory_extent_t *ram_extents,
    size_t ram_count,
    nusantara_os_memory_extent_t *extra_reservations,
    size_t extra_capacity,
    size_t *extra_count,
    nusantara_arm64_framebuffer_memory_kind_t *kind);
#endif
