/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_MAP_H
#define NUSANTARA_ARM64_FRAMEBUFFER_MAP_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-framebuffer.h"
#include "mmu.h"

typedef struct nusantara_arm64_framebuffer_mapping {
    uint64_t virtual_base;       /* Page-aligned base of the mapped window. */
    uint64_t pixel_virtual;      /* VA corresponding to physical_base. */
    uint64_t physical_base;      /* Original byte address from FDT. */
    uint64_t mapped_length;      /* Page-rounded mapped length. */
    uint64_t byte_length;        /* Usable framebuffer byte length. */
    size_t mapped_pages;
} nusantara_arm64_framebuffer_mapping_t;

typedef enum nusantara_arm64_framebuffer_map_status {
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_RANGE_OVERFLOW,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_ALREADY_MAPPED,
    NUSANTARA_ARM64_FRAMEBUFFER_MAP_MMU_FAILURE
} nusantara_arm64_framebuffer_map_status_t;

/*
 * Map the descriptor's complete page-rounded physical span into a caller-
 * selected, page-aligned kernel VA window using AttrIdx 2 (Normal Non-cacheable),
 * kernel RW and PXN+UXN. The caller must ensure there is no cacheable alias
 * for any mapped PA page and must reserve the VA window.
 *
 * On MMU allocator failure, already-installed PTEs cannot be rolled back by
 * this API; mapped_pages reports the partial progress and the caller must
 * discard/rebuild the page tables before retrying.
 */
nusantara_arm64_framebuffer_map_status_t
nusantara_arm64_framebuffer_map_range(
    nusantara_arm64_mmu_t *mmu,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    uint64_t virtual_base,
    nusantara_arm64_framebuffer_mapping_t *mapping);
#endif
