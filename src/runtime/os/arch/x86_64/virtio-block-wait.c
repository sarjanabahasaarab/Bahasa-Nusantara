#include "virtio-block-wait.h"

#include <stddef.h>

#include <stdint.h>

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
    uint8_t *device_status) {
    uint64_t start;
    uint64_t now;
    int result;

    if (queue == NULL || pool == NULL || slots == NULL || slot_count == 0u ||
        queue_memory == NULL || sync_ops == NULL || read_clock == NULL ||
        yield == NULL || completed_slot == NULL || device_status == NULL ||
        timeout_ticks == 0u || timeout_ticks > (uint64_t)INT64_MAX)
        return -1;

    start = read_clock(wait_context);
    for (;;) {
        result = nus_virtio_blk_complete_next_dma(
            queue, pool, slots, slot_count, queue_memory, sync_ops,
            sync_context, completed_slot, device_status);
        if (result != 1) return result;

        now = read_clock(wait_context);
        if ((uint64_t)(now - start) >= timeout_ticks) return 1;
        if (yield(wait_context) != 0) return -2;
    }
}
