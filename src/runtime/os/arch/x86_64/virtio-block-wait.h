#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_WAIT_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_WAIT_H

#include "virtio-block.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t (*nus_virtio_blk_clock_fn)(void *context);
typedef int (*nus_virtio_blk_yield_fn)(void *context);

/*
 * Poll the existing DMA completion dispatcher until one request completes or
 * the monotonic clock reaches timeout_ticks. timeout_ticks must be nonzero
 * and <= INT64_MAX. The clock must be monotonic; unsigned subtraction permits
 * one counter wrap. yield is called between empty polls to avoid a tight spin.
 *
 * Returns 0 on completion, 1 on timeout (request remains outstanding),
 * -1 for invalid arguments, -2 if yield fails, or the dispatcher's error.
 * Timeout never consumes a used-ring entry and never reclaims descriptors.
 */
int nus_virtio_blk_wait_complete_next_dma(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    const nus_virtio_blk_completion_slot *slots,
    uint16_t slot_count,
    const nus_dma_buffer *queue_memory,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    nus_virtio_blk_clock_fn read_clock,
    nus_virtio_blk_yield_fn yield,
    void *wait_context,
    uint64_t timeout_ticks,
    uint16_t *completed_slot,
    uint8_t *device_status);

#ifdef __cplusplus
}
#endif
#endif
