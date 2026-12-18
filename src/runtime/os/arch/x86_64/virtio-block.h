#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_H

#include <stdint.h>
#include "virtio-descriptor-chain.h"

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

/*
 * Reclaim a completion already removed from this queue's used ring.
 * The caller must synchronize the status buffer for CPU access first.
 * device_status receives S_OK, S_IOERR or S_UNSUPP.
 */
int nus_virtio_blk_reclaim(
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_virtio_queue_completion *completion,
    uint8_t *device_status);

#ifdef __cplusplus
}
#endif
#endif
