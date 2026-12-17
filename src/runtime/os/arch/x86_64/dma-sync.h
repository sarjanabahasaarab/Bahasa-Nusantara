#ifndef NUSANTARA_X86_64_DMA_SYNC_H
#define NUSANTARA_X86_64_DMA_SYNC_H

#include <stdint.h>
#include "dma-buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nus_dma_direction {
    NUS_DMA_TO_DEVICE = 1,
    NUS_DMA_FROM_DEVICE = 2,
    NUS_DMA_BIDIRECTIONAL = 3
} nus_dma_direction;

typedef int (*nus_dma_sync_range_fn)(void *context,
                                     uint64_t physical_address,
                                     uintptr_t virtual_address,
                                     uint32_t length,
                                     nus_dma_direction direction);

/*
 * Platform callbacks must perform the architecture-specific cache operation
 * and the required memory ordering for the given ownership transition.
 * This interface does not provide cache maintenance by itself. A platform
 * without coherent DMA must not install no-op callbacks.
 */
typedef struct nus_dma_sync_ops {
    nus_dma_sync_range_fn sync_for_device;
    nus_dma_sync_range_fn sync_for_cpu;
} nus_dma_sync_ops;

/* Synchronize a non-empty subrange before handing it to a DMA device. */
int nus_dma_buffer_sync_for_device(const nus_dma_buffer *buffer,
                                   uint32_t offset,
                                   uint32_t length,
                                   nus_dma_direction direction,
                                   const nus_dma_sync_ops *ops,
                                   void *context);

/* Synchronize a non-empty subrange after the device has completed its DMA. */
int nus_dma_buffer_sync_for_cpu(const nus_dma_buffer *buffer,
                                uint32_t offset,
                                uint32_t length,
                                nus_dma_direction direction,
                                const nus_dma_sync_ops *ops,
                                void *context);

#ifdef __cplusplus
}
#endif
#endif
