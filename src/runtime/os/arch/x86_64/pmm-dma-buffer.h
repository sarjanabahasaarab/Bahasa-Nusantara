#ifndef NUSANTARA_X86_64_PMM_DMA_BUFFER_H
#define NUSANTARA_X86_64_PMM_DMA_BUFFER_H

#include "dma-buffer.h"
#include "x86-bootstrap-direct-map.h"
#include "../../memory/physical-frame-allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_x86_64_pmm_dma_allocator {
    nusantara_os_physical_frame_allocator_t *pmm;
    const nus_x86_64_bootstrap_direct_map *direct_map;
    uint8_t initialized;
    uint8_t faulted;
} nus_x86_64_pmm_dma_allocator;

/*
 * Initialize a caller-owned allocator adapter over the live PMM and bounded
 * x86_64 direct map. Both dependencies must outlive every DMA buffer.
 * The backend is zero-initialized by the caller and cannot be reinitialized.
 */
int nus_x86_64_pmm_dma_allocator_init(
    nus_x86_64_pmm_dma_allocator *allocator,
    nusantara_os_physical_frame_allocator_t *pmm,
    const nus_x86_64_bootstrap_direct_map *direct_map);

/* Drop-in callbacks for nus_dma_buffer_acquire / nus_dma_buffer_release. */
int nus_x86_64_pmm_dma_allocate(
    void *context, uint32_t length, uint32_t alignment,
    uint64_t max_physical_address, nus_dma_buffer *buffer);
void nus_x86_64_pmm_dma_release(void *context, nus_dma_buffer *buffer);

#ifdef __cplusplus
}
#endif
#endif
