#ifndef NUSANTARA_X86_64_DMA_BUFFER_H
#define NUSANTARA_X86_64_DMA_BUFFER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_DMA_MAX_ALLOCATION_BYTES (16u * 1024u * 1024u)

typedef struct nus_dma_buffer {
    uint64_t physical_address;
    uintptr_t virtual_address;
    uint32_t length;
    void *allocator_token;
} nus_dma_buffer;

/* Platform allocators must provide device-visible coherent DMA memory. */
typedef int (*nus_dma_allocate_fn)(void *context, uint32_t length,
                                   uint32_t alignment,
                                   uint64_t max_physical_address,
                                   nus_dma_buffer *buffer);

/*
 * Clear all ownership fields only after complete release. Preserve the
 * original ownership metadata on failure for diagnosis or controlled recovery.
 */
typedef void (*nus_dma_release_fn)(void *context, nus_dma_buffer *buffer);

typedef struct nus_dma_constraints {
    uint32_t length;
    uint32_t alignment;
    uint32_t boundary;
    uint64_t max_physical_address;
} nus_dma_constraints;

/* buffer must be zero-initialized/empty; a live buffer is rejected unchanged. */
int nus_dma_buffer_acquire(const nus_dma_constraints *constraints,
                           nus_dma_allocate_fn allocate,
                           nus_dma_release_fn release,
                           void *context,
                           nus_dma_buffer *buffer);

int nus_dma_buffers_disjoint(const nus_dma_buffer *first,
                             const nus_dma_buffer *second);

/* Returns 0 only when backend clears ownership; negative preserves metadata. */
int nus_dma_buffer_release(nus_dma_release_fn release,
                           void *context,
                           nus_dma_buffer *buffer);

#ifdef __cplusplus
}
#endif
#endif
