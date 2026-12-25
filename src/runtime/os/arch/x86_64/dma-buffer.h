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

/*
 * The platform allocator must return device-visible, coherent DMA memory (or
 * provide equivalent cache maintenance in its implementation). This generic
 * contract does not itself establish page tables, an IOMMU mapping, cache
 * coherency, or PCI bus mastering.
 */
typedef int (*nus_dma_allocate_fn)(void *context, uint32_t length,
                                   uint32_t alignment,
                                   uint64_t max_physical_address,
                                   nus_dma_buffer *buffer);
typedef void (*nus_dma_release_fn)(void *context, nus_dma_buffer *buffer);

typedef struct nus_dma_constraints {
    uint32_t length;
    uint32_t alignment;
    uint32_t boundary;
    uint64_t max_physical_address;
} nus_dma_constraints;

/* boundary==0 disables boundary crossing checks; otherwise it must be power of two. */
int nus_dma_buffer_acquire(const nus_dma_constraints *constraints,
                           nus_dma_allocate_fn allocate,
                           nus_dma_release_fn release,
                           void *context,
                           nus_dma_buffer *buffer);

/* Returns 1 when both DMA ranges are disjoint, 0 on overlap, -1 if invalid. */
int nus_dma_buffers_disjoint(const nus_dma_buffer *first,
                             const nus_dma_buffer *second);

void nus_dma_buffer_release(nus_dma_release_fn release,
                            void *context,
                            nus_dma_buffer *buffer);

#ifdef __cplusplus
}
#endif
#endif
