#include "virtio-block.h"

#include <stddef.h>
#include <stdint.h>

static void store_le32(uint8_t *destination, uint32_t value) {
    destination[0] = (uint8_t)value;
    destination[1] = (uint8_t)(value >> 8);
    destination[2] = (uint8_t)(value >> 16);
    destination[3] = (uint8_t)(value >> 24);
}

static void store_le64(uint8_t *destination, uint64_t value) {
    store_le32(destination, (uint32_t)value);
    store_le32(destination + 4u, (uint32_t)(value >> 32));
}

int nus_virtio_blk_prepare_rw(
    uint32_t operation,
    uint64_t sector,
    uint32_t data_length,
    uint64_t capacity_sectors,
    uint64_t header_dma_address,
    uint64_t data_dma_address,
    uint64_t status_dma_address,
    uint8_t *status_storage,
    nus_virtio_blk_request *request) {
    uint64_t sector_count;
    uint64_t last_sector;
    uint64_t header_last;
    uint64_t data_last;
    uint8_t *header_bytes;

    if (request == NULL) return -1;
    request->status = NULL;
    request->segment_count = 0u;
    request->descriptor_head = NUS_VIRTIO_DESC_OWNER_FREE;
    request->data_length = 0u;
    request->operation = operation;
    request->submitted = 0u;
    request->segments[0].address = 0u;
    request->segments[0].length = 0u;
    request->segments[0].flags = 0u;
    request->segments[1].address = 0u;
    request->segments[1].length = 0u;
    request->segments[1].flags = 0u;
    request->segments[2].address = 0u;
    request->segments[2].length = 0u;
    request->segments[2].flags = 0u;

    if (operation != NUS_VIRTIO_BLK_T_IN &&
        operation != NUS_VIRTIO_BLK_T_OUT) return -2;
    if (data_length == 0u ||
        (data_length % NUS_VIRTIO_BLK_SECTOR_SIZE) != 0u) return -3;
    if (header_dma_address == 0u || data_dma_address == 0u ||
        status_dma_address == 0u || status_storage == NULL) return -4;
    if ((uint64_t)(sizeof(nus_virtio_blk_request_header) - 1u) >
            UINT64_MAX - header_dma_address ||
        (uint64_t)(data_length - 1u) > UINT64_MAX - data_dma_address ||
        status_dma_address == UINT64_MAX) return -5;

    header_last = header_dma_address +
        (uint64_t)sizeof(nus_virtio_blk_request_header) - 1u;
    data_last = data_dma_address + (uint64_t)data_length - 1u;
    if (!(header_last < data_dma_address || data_last < header_dma_address) ||
        !(header_last < status_dma_address || status_dma_address < header_dma_address) ||
        !(data_last < status_dma_address || status_dma_address < data_dma_address))
        return -8;

    sector_count = (uint64_t)data_length / NUS_VIRTIO_BLK_SECTOR_SIZE;
    if (sector > UINT64_MAX - (sector_count - 1u)) return -6;
    last_sector = sector + sector_count - 1u;
    if (capacity_sectors == 0u || last_sector >= capacity_sectors) return -7;

    header_bytes = (uint8_t *)&request->header;
    store_le32(header_bytes, operation);
    store_le32(header_bytes + 4u, 0u);
    store_le64(header_bytes + 8u, sector);
    *status_storage = NUS_VIRTIO_BLK_STATUS_PENDING;
    request->status = status_storage;

    request->segments[0].address = header_dma_address;
    request->segments[0].length = (uint32_t)sizeof(nus_virtio_blk_request_header);
    request->segments[0].flags = 0u;
    request->segments[1].address = data_dma_address;
    request->segments[1].length = data_length;
    request->segments[1].flags =
        operation == NUS_VIRTIO_BLK_T_IN ? NUS_VIRTIO_DESC_F_WRITE : 0u;
    request->segments[2].address = status_dma_address;
    request->segments[2].length = 1u;
    request->segments[2].flags = NUS_VIRTIO_DESC_F_WRITE;
    request->segment_count = 3u;
    request->data_length = data_length;
    return 0;
}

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
    uint8_t *status_storage) {
    uint16_t head;

    if (queue == NULL || pool == NULL || request == NULL) return -1;
    if (pool->queue != queue || queue->descriptors == NULL) return -2;
    if (request->submitted != 0u) return -3;
    if (nus_virtio_blk_prepare_rw(
            operation, sector, data_length, capacity_sectors,
            header_dma_address, data_dma_address, status_dma_address,
            status_storage, request) != 0) return -4;
    if (nus_virtio_descriptor_chain_allocate(
            pool, request->segments, request->segment_count, &head) != 0)
        return -5;
    if (nus_virtio_split_queue_submit(queue, head) != 0) {
        (void)nus_virtio_descriptor_chain_release(pool, head);
        return -6;
    }

    request->descriptor_head = head;
    request->submitted = 1u;
    return 0;
}

int nus_virtio_blk_reclaim(
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_virtio_queue_completion *completion,
    uint8_t *device_status) {
    uint32_t expected_length;
    uint8_t status;

    if (pool == NULL || request == NULL || completion == NULL ||
        device_status == NULL) return -1;
    if (request->submitted == 0u ||
        request->descriptor_head == NUS_VIRTIO_DESC_OWNER_FREE) return -2;
    if (pool->queue == NULL || pool->queue->descriptors == NULL) return -3;
    if (completion->descriptor_head != request->descriptor_head) return -4;

    expected_length = request->operation == NUS_VIRTIO_BLK_T_IN
        ? request->data_length + 1u : 1u;
    if (completion->length != expected_length) return -5;
    if (request->status == NULL) return -6;

    status = *request->status;
    if (nus_virtio_descriptor_chain_release(
            pool, request->descriptor_head) != 0) return -7;

    request->descriptor_head = NUS_VIRTIO_DESC_OWNER_FREE;
    request->submitted = 0u;
    *device_status = status;
    if (status != NUS_VIRTIO_BLK_S_OK &&
        status != NUS_VIRTIO_BLK_S_IOERR &&
        status != NUS_VIRTIO_BLK_S_UNSUPP) return -8;
    return 0;
}
