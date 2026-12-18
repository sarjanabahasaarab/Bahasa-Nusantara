#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_H

#include <stdint.h>
#include "virtio-descriptor-chain.h"
#include "dma-sync.h"
#include "virtio-pci-notify.h"
#include "virtio-pci-features.h"
#define NUS_VIRTIO_BLK_F_FLUSH 9u

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_BLK_SECTOR_SIZE 512u
#define NUS_VIRTIO_BLK_T_IN  0u
#define NUS_VIRTIO_BLK_T_OUT 1u
#define NUS_VIRTIO_BLK_T_FLUSH 4u
#define NUS_VIRTIO_BLK_S_OK  0u
#define NUS_VIRTIO_BLK_S_IOERR 1u
#define NUS_VIRTIO_BLK_S_UNSUPP 2u
#define NUS_VIRTIO_BLK_STATUS_PENDING 0xFFu

typedef struct nus_virtio_blk_request_header {
    uint32_t type;
    uint32_t reserved;
    uint64_t sector;
} nus_virtio_blk_request_header;

typedef struct nus_virtio_blk_request {
    nus_virtio_blk_request_header header;
    uint8_t *status;
    nus_virtio_segment segments[3];
    uint16_t segment_count;
    uint16_t descriptor_head;
    uint32_t data_length;
    uint32_t operation;
    uint8_t submitted;
} nus_virtio_blk_request;

/*
 * Prepare one bounded READ or WRITE request. capacity_sectors is expressed
 * in 512-byte sectors as required by VirtIO Block. The caller supplies
 * device-visible DMA addresses for header, data and status storage.
 *
 * READ: device writes data and status; WRITE: device reads data and writes
 * status. This routine only prepares request metadata.
 */
int nus_virtio_blk_prepare_rw(
    uint32_t operation,
    uint64_t sector,
    uint32_t data_length,
    uint64_t capacity_sectors,
    uint64_t header_dma_address,
    uint64_t data_dma_address,
    uint64_t status_dma_address,
    uint8_t *status_storage,
    nus_virtio_blk_request *request);

/*
 * Prepare a cache flush request. The caller must pass flush_feature_negotiated
 * only after successfully negotiating VIRTIO_BLK_F_FLUSH with the device.
 */
int nus_virtio_blk_prepare_flush(
    uint8_t flush_feature_negotiated,
    uint64_t header_dma_address,
    uint64_t status_dma_address,
    uint8_t *status_storage,
    nus_virtio_blk_request *request);

/*
 * Submit a DMA-backed FLUSH request. Requires negotiated VIRTIO_BLK_F_FLUSH;
 * header/status buffers and queue memory must remain mapped until completion.
 */
int nus_virtio_blk_submit_flush_dma(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_dma_buffer *queue_memory,
    const nus_dma_buffer *header_memory,
    const nus_dma_buffer *status_memory,
    const nus_virtio_pci_common_io *common,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    const nus_virtio_notify_io *notify,
    const nus_virtio_pci_queue_config *queue_config);

/*
 * Allocate a descriptor chain and publish its head to the available ring.
 * The caller must perform required DMA synchronization before this call and
 * ring the device notification after it succeeds. Queue memory and all
 * request buffers must be device-visible and remain valid until reclamation.
 */
int nus_virtio_blk_submit_rw(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    uint32_t operation,
    uint64_t sector,
    uint32_t data_length,
    uint64_t capacity_sectors,
    uint64_t header_dma_address,
    uint64_t data_dma_address,
    uint64_t status_dma_address,
    uint8_t *status_storage);

/* Reclaim a completion already removed from this queue's used ring. */
int nus_virtio_blk_reclaim(
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_virtio_queue_completion *completion,
    uint8_t *device_status);

/*
 * DMA-backed submission. Buffers must be dedicated, device-visible mappings:
 * header length >= 16, data length >= requested bytes, status length >= 1.
 * queue_memory must be the same DMA allocation used to initialize queue.
 * On return -11, the request is already published and remains outstanding;
 * call nus_virtio_blk_notify_pending() to retry its doorbell.
 */
int nus_virtio_blk_submit_dma(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_dma_buffer *queue_memory,
    const nus_dma_buffer *header_memory,
    const nus_dma_buffer *data_memory,
    const nus_dma_buffer *status_memory,
    uint32_t operation,
    uint64_t sector,
    uint32_t data_length,
    uint64_t capacity_sectors,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    const nus_virtio_notify_io *notify,
    const nus_virtio_pci_queue_config *queue_config);

/* Retry the doorbell after a notification callback failure. */
int nus_virtio_blk_notify_pending(
    nus_virtio_split_queue *queue,
    const nus_dma_buffer *queue_memory,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    const nus_virtio_notify_io *notify,
    const nus_virtio_pci_queue_config *queue_config);

/*
 * Consume one completion, synchronize queue/status for CPU, then reclaim
 * descriptors. This convenience API requires exactly one outstanding request
 * on the queue; use a completion dispatcher for concurrent outstanding I/O.
 * Returns 1 if no completion is available, 0 on success.
 */
int nus_virtio_blk_complete_dma(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_dma_buffer *queue_memory,
    const nus_dma_buffer *status_memory,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    uint8_t *device_status);

/* One caller-owned dispatch slot for an outstanding block request. */
typedef struct nus_virtio_blk_completion_slot {
    nus_virtio_blk_request *request;
    const nus_dma_buffer *status_memory;
    const nus_dma_buffer *data_memory; /* Required for READ; ignored for WRITE. */
} nus_virtio_blk_completion_slot;

/*
 * Complete the next device-used entry by matching its descriptor head to
 * exactly one live slot. Queue/status memory is synchronized before the
 * completion is consumed. Callers must serialize dispatch per queue.
 * completed_slot receives the matching array index on success.
 * Returns 1 when no completion is ready, 0 on success, negative on error.
 */
int nus_virtio_blk_complete_next_dma(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    const nus_virtio_blk_completion_slot *slots,
    uint16_t slot_count,
    const nus_dma_buffer *queue_memory,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    uint16_t *completed_slot,
    uint8_t *device_status);

#ifdef __cplusplus
}
#endif
#endif
