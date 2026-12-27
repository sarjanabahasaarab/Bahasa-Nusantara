#ifndef NUSANTARA_X86_64_DMA_BUFFER_H
#define NUSANTARA_X86_64_DMA_BUFFER_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_DMA_MAX_ALLOCATION_BYTES (16u * 1024u * 1024u)
typedef struct nus_dma_buffer { uint64_t physical_address; uintptr_t virtual_address; uint32_t length; void *allocator_token; } nus_dma_buffer;
/* Platform allocators must return device-visible coherent DMA memory or provide equivalent cache maintenance. */
typedef int (*nus_dma_allocate_fn)(void *, uint32_t, uint32_t, uint64_t, nus_dma_buffer *);
/* Clear all ownership fields only after complete release; preserve them on failure for retry. */
typedef void (*nus_dma_release_fn)(void *, nus_dma_buffer *);
typedef struct nus_dma_constraints { uint32_t length; uint32_t alignment; uint32_t boundary; uint64_t max_physical_address; } nus_dma_constraints;
int nus_dma_buffer_acquire(const nus_dma_constraints *, nus_dma_allocate_fn, nus_dma_release_fn, void *, nus_dma_buffer *);
int nus_dma_buffers_disjoint(const nus_dma_buffer *, const nus_dma_buffer *);
/* 0 means released; negative means failure and ownership metadata remains available for retry. */
int nus_dma_buffer_release(nus_dma_release_fn, void *, nus_dma_buffer *);
#ifdef __cplusplus
}
#endif
#endif
