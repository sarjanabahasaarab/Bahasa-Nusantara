#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_DMA_RESOURCES_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_DMA_RESOURCES_H
#include <stdint.h>
#include "dma-buffer.h"
#include "virtio-queue.h"
#include "virtio-descriptor-chain.h"
#include "virtio-pci-common.h"

typedef enum {
    NUS_VIRTIO_BLK_DMA_RESOURCES_EMPTY = 0,
    NUS_VIRTIO_BLK_DMA_RESOURCES_READY = 1,
    NUS_VIRTIO_BLK_DMA_RESOURCES_FAULTED = 2
} nus_virtio_blk_dma_resources_state;

typedef struct {
    nus_dma_buffer queue_memory;
    nus_dma_buffer header_memory;
    nus_dma_buffer data_memory;
    nus_dma_buffer status_memory;
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool descriptor_pool;
    nus_virtio_pci_queue_config queue_config;
    nus_virtio_blk_dma_resources_state state;
} nus_virtio_blk_dma_resources;

/* Provision four disjoint device-visible buffers, bind the split ring and
 * descriptor pool, then program/read back the selected modern PCI queue.
 *
 * The resource object and descriptor-owner array must be zero-initialized and
 * remain alive for the device lifetime. The caller must keep PCI Bus Master
 * disabled while this function runs. On failure before queue programming,
 * successfully acquired buffers are released in reverse order. Once queue
 * programming begins, any failure retains every allocation and marks the
 * object FAULTED: the device may have observed queue addresses/enable and a
 * reset/quiescence proof is required before memory can be reclaimed.
 *
 * Success does NOT enable Bus Master, notify the queue, set DRIVER_OK, install
 * interrupts, or submit requests. Caller must serialize device lifecycle. */
int nus_virtio_blk_dma_resources_provision(
    nus_virtio_blk_dma_resources *resources,
    const nus_virtio_pci_common_io *common,
    nus_dma_allocate_fn allocate, nus_dma_release_fn release,
    void *allocator_context, uint64_t max_physical_address,
    uint16_t queue_index, uint16_t queue_size,
    uint32_t data_buffer_bytes,
    const nus_virtio_queue_ops *queue_ops, void *queue_context,
    uint16_t *descriptor_owners, uint16_t descriptor_owner_capacity);

/* True only when all four buffers are live, pairwise disjoint, and the queue
 * configuration readback matches the software queue binding. */
int nus_virtio_blk_dma_resources_validate(
    const nus_virtio_blk_dma_resources *resources);
#endif
