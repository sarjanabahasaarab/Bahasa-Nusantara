#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_DEVICE_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_DEVICE_H

#include "virtio-block-wait.h"
#include "../../components/09-block-device-io.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nus_virtio_blk_device_state {
    NUS_VIRTIO_BLK_DEVICE_READY = 1u,
    NUS_VIRTIO_BLK_DEVICE_BUSY = 2u,
    NUS_VIRTIO_BLK_DEVICE_FAULTED = 3u
} nus_virtio_blk_device_state;

/*
 * Single-request, blocking adapter from the existing DMA-backed VirtIO Block
 * queue to the generic NUS block-device contract.
 *
 * The adapter uses one caller-owned DMA bounce buffer, one request header,
 * one status byte and one split queue. It intentionally permits only one
 * outstanding request. All DMA allocations and callback contexts must remain
 * valid until the device is reset and DMA is proven quiescent.
 *
 * A timeout, failed completion dispatch or unrecoverable doorbell failure
 * moves the adapter to FAULTED. It will not reuse or release possibly-live DMA
 * memory. Hardware reset/quiescence and software queue reinitialization are
 * explicit external recovery steps; this adapter does not fake them.
 *
 * Calls must be serialized by the caller. This adapter does not provide an
 * SMP lock or interrupt-safe concurrency.
 */
typedef struct nus_virtio_blk_block_device {
    nus_virtio_split_queue *queue;
    nus_virtio_descriptor_pool *pool;
    nus_dma_buffer queue_memory;
    nus_dma_buffer header_memory;
    nus_dma_buffer data_memory;
    nus_dma_buffer status_memory;
    nus_virtio_pci_common_io common;
    nus_dma_sync_ops sync_ops;
    void *sync_context;
    nus_virtio_notify_io notify;
    nus_virtio_pci_queue_config queue_config;
    nus_virtio_blk_clock_fn read_clock;
    nus_virtio_blk_yield_fn yield;
    void *wait_context;
    uint64_t capacity_sectors;
    uint64_t timeout_ticks;
    nus_virtio_blk_request request;
    nus_virtio_blk_completion_slot completion_slot;
    nus_virtio_blk_device_state state;
} nus_virtio_blk_block_device;

/*
 * Bind an already initialized and DRIVER_OK VirtIO Block queue to a generic
 * 512-byte-sector block device. DMA buffers are copied as descriptors, not
 * allocated. queue/pool and every DMA backing allocation remain caller-owned.
 */
int nus_virtio_blk_block_device_init(
    nus_virtio_blk_block_device *context,
    nus_block_device *device,
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    const nus_dma_buffer *queue_memory,
    const nus_dma_buffer *header_memory,
    const nus_dma_buffer *data_memory,
    const nus_dma_buffer *status_memory,
    const nus_virtio_pci_common_io *common,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    const nus_virtio_notify_io *notify,
    const nus_virtio_pci_queue_config *queue_config,
    nus_virtio_blk_clock_fn read_clock,
    nus_virtio_blk_yield_fn yield,
    void *wait_context,
    uint64_t capacity_sectors,
    uint64_t timeout_ticks);

/* Compatible with nus_fs_journal_flush_fn. Requires negotiated FLUSH support. */
int nus_virtio_blk_block_device_flush(void *context);

/* A faulted adapter must be quiesced and reinitialized; it cannot be reused. */
int nus_virtio_blk_block_device_is_faulted(
    const nus_virtio_blk_block_device *context);

#ifdef __cplusplus
}
#endif
#endif
