/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_H
#define NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_H
#include "framebuffer-map.h"
#include "framebuffer-window.h"
typedef enum nusantara_arm64_framebuffer_window_map_status {
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_WINDOW_ERROR,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_MAP_ERROR,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_PARTIAL,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_UNMAP_ERROR,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_RELEASE_ERROR,
    NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_MAP_RECOVERY_REQUIRED
} nusantara_arm64_framebuffer_window_map_status_t;
typedef struct nusantara_arm64_framebuffer_window_mapping {
    nusantara_arm64_framebuffer_window_lease_t lease;
    nusantara_arm64_framebuffer_mapping_t mapping;
    int active;
    int requires_page_table_rebuild;
} nusantara_arm64_framebuffer_window_mapping_t;
/*
 * Reserve the complete page-rounded physical span and map it in the window.
 * On a failure before any PTE is installed, the lease is released. If the
 * mapper reports partial PTE installation, the lease is retained and MUST
 * NOT be released until the caller has rebuilt/cleared those page tables.
 * Successful mappings retain their lease for the entire mapping lifetime.
 */
nusantara_arm64_framebuffer_window_map_status_t
nusantara_arm64_framebuffer_window_map(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_arm64_framebuffer_memory_kind_t memory_kind,
    nusantara_arm64_framebuffer_window_mapping_t *result);
/*
 * Unmap a complete mapping, invalidate EL1 TLB, then release its VA lease.
 * On failure, the lease is retained. Allocator operations must be serialized.
 */
nusantara_arm64_framebuffer_window_map_status_t
nusantara_arm64_framebuffer_window_unmap(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_mmu_t *mmu,
    nusantara_arm64_framebuffer_window_mapping_t *mapping);
/*
 * Call ONLY after the address-space owner rebuilt/cleared all page tables
 * containing a partial mapping and completed the required TLB invalidation.
 */
nusantara_arm64_framebuffer_window_map_status_t
nusantara_arm64_framebuffer_window_release_after_rebuild(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_mapping_t *mapping);
#endif
