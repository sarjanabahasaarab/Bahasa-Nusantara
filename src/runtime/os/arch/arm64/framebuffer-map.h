/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_MAP_H
#define NUSANTARA_ARM64_FRAMEBUFFER_MAP_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-framebuffer.h"
#include "framebuffer-pmm.h"
#include "mmu.h"
typedef struct nusantara_arm64_framebuffer_mapping {
    uint64_t virtual_base;
    uint64_t pixel_virtual;
    uint64_t physical_base;
    uint64_t mapped_length;
    uint64_t byte_length;
    size_t mapped_pages;
    nusantara_arm64_framebuffer_memory_kind_t memory_kind;
} nusantara_arm64_framebuffer_mapping_t;
typedef enum nusantara_arm64_framebuffer_map_status {
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_ALREADY_MAPPED,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_MMU_FAILURE
} nusantara_arm64_framebuffer_map_status_t;
/*
 * Map the descriptor's complete page-rounded span.
 * RAM-backed: AttrIdx 2, Normal Non-cacheable (MAIR 0x44).
 * Device/MMIO: AttrIdx 1, Device-nGnRE (MAIR 0x04).
 * Both are kernel RW and PXN+UXN. The caller reserves the VA window and
 * prevents conflicting aliases. MAIR must be installed by mmu-control.
 * Partial PTE installation on allocator failure is reported in mapped_pages;
 * rebuild the page tables before retrying because this API has no rollback.
 */
nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_map_range_with_kind(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_arm64_framebuffer_memory_kind_t memory_kind,
    uint64_t virtual_base,
    nusantara_arm64_framebuffer_mapping_t *mapping);
/* Remove a complete mapping after verifying its physical pages and MAIR AttrIdx. */
nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_unmap_range(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_framebuffer_mapping_t *mapping);
/* Compatibility entry point: maps as RAM-backed Normal Non-cacheable. */
nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_map_range(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    uint64_t virtual_base,
    nusantara_arm64_framebuffer_mapping_t *mapping);
#endif
