/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_BOOTSTRAP_DMA_BUFFER_H
#define NUSANTARA_X86_64_BOOTSTRAP_DMA_BUFFER_H
#include "dma-buffer.h"
#include "x86-bootstrap-direct-map.h"
#include "x86-bootstrap-pmm-page-table.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef uint64_t (*nus_x86_64_bootstrap_pmm_release_run_fn)(uint64_t base, uint64_t frame_count);
typedef struct nus_x86_64_bootstrap_dma_allocator {
    nus_x86_64_bootstrap_pmm_allocate_fn allocate_frame;
    nus_x86_64_bootstrap_pmm_release_fn release_frame;
    nus_x86_64_bootstrap_pmm_release_run_fn release_run;
    const nus_x86_64_bootstrap_direct_map *direct_map;
    uint8_t initialized;
    uint8_t faulted;
} nus_x86_64_bootstrap_dma_allocator;
/* BSP-only adapter. release_run must validate the entire range before mutation. Zero-init before use. */
int nus_x86_64_bootstrap_dma_allocator_init(
    nus_x86_64_bootstrap_dma_allocator *allocator,
    nus_x86_64_bootstrap_pmm_allocate_fn allocate_frame,
    nus_x86_64_bootstrap_pmm_release_fn release_frame,
    nus_x86_64_bootstrap_pmm_release_run_fn release_run,
    const nus_x86_64_bootstrap_direct_map *direct_map);
int nus_x86_64_bootstrap_dma_allocate(
    void *context, uint32_t length, uint32_t alignment,
    uint64_t max_physical_address, nus_dma_buffer *buffer);
void nus_x86_64_bootstrap_dma_release(void *context, nus_dma_buffer *buffer);
#ifdef __cplusplus
}
#endif
#endif
