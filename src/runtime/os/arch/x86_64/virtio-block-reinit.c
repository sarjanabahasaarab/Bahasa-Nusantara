#include "virtio-block-reinit.h"

#include <stddef.h>

int nus_virtio_blk_reinitialize_after_quiescence(
    const nus_virtio_blk_recovery_guard *guard,
    const nus_dma_buffer *queue_memory,
    uint16_t queue_size,
    const nus_virtio_queue_ops *queue_ops,
    void *queue_context,
    uint16_t *owner_heads,
    uint16_t owner_count,
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool) {
    uint32_t required_bytes;

    if (guard == NULL || queue_memory == NULL || queue_ops == NULL ||
        owner_heads == NULL || queue == NULL || pool == NULL) return -1;

    /* A drained queue is not enough: hardware must be known to be quiesced. */
    if (guard->dma_quiesced != 1u ||
        nus_virtio_blk_recovery_may_release_dma(guard) != 1) return -2;

    if (owner_count != queue_size ||
        nus_virtio_split_queue_required_bytes(queue_size, &required_bytes) != 0)
        return -3;
    if (queue_memory->length < required_bytes ||
        queue_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        queue_memory->virtual_address == (uintptr_t)0u ||
        queue_memory->physical_address == 0u) return -4;

    /* Both initializers mutate caller memory; all validation precedes them. */
    if (nus_virtio_split_queue_init(
            queue_memory, queue_size, queue_ops, queue_context, queue) != 0)
        return -5;
    if (nus_virtio_descriptor_pool_init(
            queue, owner_heads, owner_count, pool) != 0) return -6;
    return 0;
}
