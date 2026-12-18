#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_H

#include <stdint.h>
#include "virtio-descriptor-chain.h"
#include "dma-sync.h"
#include "virtio-pci-notify.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_BLK_SECTOR_SIZE 512u
#define NUS_VIRTIO_BLK_T_IN  0u
#define NUS_VIRTIO_BLK_T_OUT 1u
#define NUS_VIRTIO_BLK_S_OK  0u
#define NUS_VIRTIO_BLK_S_IOERR 1u
#define NUS_VIRTIO_BLK_S_UNSUPP 2u
#define NUS_VIRTIO_BLK_STATUS_PENDING 0xFFu
#define NUS_VIRTIO_BLK_CONFIG_RETRIES 8u

typedef struct nus_virtio_blk_capacity {
    uint64_t sectors;
    uint64_t bytes;
} nus_virtio_blk_capacity;

/* Read common_cfg.config_generation and device_cfg.capacity via mapped,
 * width-checked platform accessors. Device config capacity is in 512-byte
 * sectors regardless of the guest-visible logical block size. */
typedef int (*nus_virtio_blk_read_generation_fn)(void *context, uint8_t *generation);
typedef int (*nus_virtio_blk_read_capacity_fn)(void *context, uint64_t *sectors);

/* Read a stable capacity snapshot, retrying if config_generation changes. */
int nus_virtio_blk_get_capacity(nus_virtio_blk_read_generation_fn read_generation,
                                nus_virtio_blk_read_capacity_fn read_capacity,
                                void *context,
                                nus_virtio_blk_capacity *capacity);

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

int nus_virtio_blk_prepare_rw(uint32_t operation, uint64_t sector,
    uint32_t data_length, uint64_t capacity_sectors,
    uint64_t header_dma_address, uint64_t data_dma_address,
    uint64_t status_dma_address, uint8_t *status_storage,
    nus_virtio_blk_request *request);

int nus_virtio_blk_submit_rw(nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool, nus_virtio_blk_request *request,
    uint32_t operation, uint64_t sector, uint32_t data_length,
    uint64_t capacity_sectors, uint64_t header_dma_address,
    uint64_t data_dma_address, uint64_t status_dma_address,
    uint8_t *status_storage);

int nus_virtio_blk_reclaim(nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_virtio_queue_completion *completion, uint8_t *device_status);

int nus_virtio_blk_submit_dma(nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool, nus_virtio_blk_request *request,
    const nus_dma_buffer *queue_memory, const nus_dma_buffer *header_memory,
    const nus_dma_buffer *data_memory, const nus_dma_buffer *status_memory,
    uint32_t operation, uint64_t sector, uint32_t data_length,
    uint64_t capacity_sectors, const nus_dma_sync_ops *sync_ops,
    void *sync_context, const nus_virtio_notify_io *notify,
    const nus_virtio_pci_queue_config *queue_config);

int nus_virtio_blk_notify_pending(const nus_dma_buffer *queue_memory,
    const nus_dma_sync_ops *sync_ops, void *sync_context,
    const nus_virtio_notify_io *notify,
    const nus_virtio_pci_queue_config *queue_config);

int nus_virtio_blk_complete_dma(nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool, nus_virtio_blk_request *request,
    const nus_dma_buffer *queue_memory, const nus_dma_buffer *status_memory,
    const nus_dma_sync_ops *sync_ops, void *sync_context,
    uint8_t *device_status);

typedef struct nus_virtio_blk_completion_slot {
    nus_virtio_blk_request *request;
    const nus_dma_buffer *status_memory;
    const nus_dma_buffer *data_memory;
} nus_virtio_blk_completion_slot;

int nus_virtio_blk_complete_next_dma(nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    const nus_virtio_blk_completion_slot *slots, uint16_t slot_count,
    const nus_dma_buffer *queue_memory, const nus_dma_sync_ops *sync_ops,
    void *sync_context, uint16_t *completed_slot, uint8_t *device_status);

#ifdef __cplusplus
}
#endif
#endif
