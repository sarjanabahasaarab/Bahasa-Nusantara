#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_REINIT_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_REINIT_H

#include "virtio-block-recovery.h"
#include "virtio-descriptor-chain.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Reinitialize software queue and descriptor ownership only after the caller
 * has established device DMA quiescence. This function does not stop/reset
 * hardware or establish quiescence itself.
 */
int nus_virtio_blk_reinitialize_after_quiescence(
    const nus_virtio_blk_recovery_guard *guard,
    const nus_dma_buffer *queue_memory,
    uint16_t queue_size,
    const nus_virtio_queue_ops *queue_ops,
    void *queue_context,
    uint16_t *owner_heads,
    uint16_t owner_count,
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool);

#ifdef __cplusplus
}
#endif
#endif
