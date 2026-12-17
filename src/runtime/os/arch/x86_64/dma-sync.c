#include "dma-sync.h"

#include <stddef.h>
#include <stdint.h>

static int nus_dma_sync_arguments_valid(const nus_dma_buffer *buffer,
                                        uint32_t offset,
                                        uint32_t length,
                                        nus_dma_direction direction,
                                        const nus_dma_sync_ops *ops) {
    uint64_t physical_start;
    uintptr_t virtual_start;

    if (buffer == NULL || ops == NULL) return 0;
    if (buffer->virtual_address == (uintptr_t)0u) return 0;
    if (buffer->length == 0u ||
        buffer->length > NUS_DMA_MAX_ALLOCATION_BYTES) return 0;
    if (length == 0u || offset > buffer->length) return 0;
    if (length > buffer->length - offset) return 0;
    if (direction != NUS_DMA_TO_DEVICE &&
        direction != NUS_DMA_FROM_DEVICE &&
        direction != NUS_DMA_BIDIRECTIONAL) return 0;
    if (buffer->physical_address > UINT64_MAX - (uint64_t)offset) return 0;
    if (buffer->virtual_address > UINTPTR_MAX - (uintptr_t)offset) return 0;

    physical_start = buffer->physical_address + (uint64_t)offset;
    virtual_start = buffer->virtual_address + (uintptr_t)offset;
    if ((uint64_t)(length - 1u) > UINT64_MAX - physical_start) return 0;
    if ((uintptr_t)(length - 1u) > UINTPTR_MAX - virtual_start) return 0;
    return 1;
}

int nus_dma_buffer_sync_for_device(const nus_dma_buffer *buffer,
                                   uint32_t offset,
                                   uint32_t length,
                                   nus_dma_direction direction,
                                   const nus_dma_sync_ops *ops,
                                   void *context) {
    uint64_t physical_address;
    uintptr_t virtual_address;

    if (!nus_dma_sync_arguments_valid(buffer, offset, length, direction, ops))
        return -1;
    if (ops->sync_for_device == NULL) return -2;

    physical_address = buffer->physical_address + (uint64_t)offset;
    virtual_address = buffer->virtual_address + (uintptr_t)offset;
    if (ops->sync_for_device(context, physical_address, virtual_address,
                             length, direction) != 0) return -3;
    return 0;
}

int nus_dma_buffer_sync_for_cpu(const nus_dma_buffer *buffer,
                                uint32_t offset,
                                uint32_t length,
                                nus_dma_direction direction,
                                const nus_dma_sync_ops *ops,
                                void *context) {
    uint64_t physical_address;
    uintptr_t virtual_address;

    if (!nus_dma_sync_arguments_valid(buffer, offset, length, direction, ops))
        return -1;
    if (ops->sync_for_cpu == NULL) return -2;

    physical_address = buffer->physical_address + (uint64_t)offset;
    virtual_address = buffer->virtual_address + (uintptr_t)offset;
    if (ops->sync_for_cpu(context, physical_address, virtual_address,
                          length, direction) != 0) return -3;
    return 0;
}
