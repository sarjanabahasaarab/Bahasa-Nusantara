#include "virtio-block.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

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


int nus_virtio_blk_prepare_flush(
    uint8_t flush_feature_negotiated,
    uint64_t header_dma_address,
    uint64_t status_dma_address,
    uint8_t *status_storage,
    nus_virtio_blk_request *request) {
    uint8_t *header_bytes;
    uint64_t header_last;

    if (request == NULL) return -1;
    request->status = NULL;
    request->segment_count = 0u;
    request->descriptor_head = NUS_VIRTIO_DESC_OWNER_FREE;
    request->data_length = 0u;
    request->operation = NUS_VIRTIO_BLK_T_FLUSH;
    request->submitted = 0u;
    memset(request->segments, 0, sizeof(request->segments));

    if (flush_feature_negotiated == 0u) return -2;
    if (header_dma_address == 0u || status_dma_address == 0u ||
        status_storage == NULL) return -3;
    if ((uint64_t)(sizeof(nus_virtio_blk_request_header) - 1u) >
            UINT64_MAX - header_dma_address ||
        status_dma_address == UINT64_MAX) return -4;
    header_last = header_dma_address +
        (uint64_t)sizeof(nus_virtio_blk_request_header) - 1u;
    if (!(header_last < status_dma_address ||
          status_dma_address < header_dma_address)) return -5;

    header_bytes = (uint8_t *)&request->header;
    store_le32(header_bytes, NUS_VIRTIO_BLK_T_FLUSH);
    store_le32(header_bytes + 4u, 0u);
    store_le64(header_bytes + 8u, 0u);
    *status_storage = NUS_VIRTIO_BLK_STATUS_PENDING;
    request->status = status_storage;

    request->segments[0].address = header_dma_address;
    request->segments[0].length =
        (uint32_t)sizeof(nus_virtio_blk_request_header);
    request->segments[0].flags = 0u;
    request->segments[1].address = status_dma_address;
    request->segments[1].length = 1u;
    request->segments[1].flags = NUS_VIRTIO_DESC_F_WRITE;
    request->segment_count = 2u;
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

static int dma_buffer_has_range(const nus_dma_buffer *buffer, uint32_t length) {
    if (buffer == NULL || buffer->virtual_address == (uintptr_t)0u ||
        buffer->physical_address == 0u || length == 0u ||
        buffer->length < length) return 0;
    if ((uint64_t)(length - 1u) >
            UINT64_MAX - buffer->physical_address ||
        (uintptr_t)(length - 1u) >
            UINTPTR_MAX - buffer->virtual_address) return 0;
    return 1;
}

static int queue_config_matches_memory(
    const nus_virtio_split_queue *queue,
    const nus_dma_buffer *memory,
    const nus_virtio_pci_queue_config *config) {
    uint32_t descriptor_bytes;
    uint32_t available_bytes;
    uint32_t used_offset;
    uint32_t remainder;
    uint32_t addition;
    if (queue == NULL || memory == NULL || config == NULL ||
        !nus_virtio_split_queue_matches_memory(queue, memory) ||
        config->queue_size != queue->queue_size) return 0;
    descriptor_bytes = (uint32_t)queue->queue_size * 16u;
    available_bytes = 4u + (uint32_t)queue->queue_size * 2u;
    if (descriptor_bytes > UINT32_MAX - available_bytes) return 0;
    remainder = (descriptor_bytes + available_bytes) & 3u;
    addition = remainder == 0u ? 0u : 4u - remainder;
    if (descriptor_bytes + available_bytes > UINT32_MAX - addition) return 0;
    used_offset = descriptor_bytes + available_bytes + addition;
    if (memory->physical_address > UINT64_MAX - used_offset ||
        memory->physical_address > UINT64_MAX - descriptor_bytes) return 0;
    return config->descriptor_address == memory->physical_address &&
           config->available_address == memory->physical_address + descriptor_bytes &&
           config->used_address == memory->physical_address + used_offset;
}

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
    const nus_virtio_pci_queue_config *queue_config) {
    uint8_t *header_cpu;
    uint8_t *status_cpu;
    uint16_t head;

    if (queue == NULL || pool == NULL || request == NULL ||
        sync_ops == NULL || notify == NULL || queue_config == NULL)
        return -1;
    if (pool->queue != queue || queue->descriptors == NULL ||
        request->submitted != 0u) return -2;
    if (queue_memory == NULL || header_memory == NULL ||
        data_memory == NULL || status_memory == NULL ||
        queue_memory->length == 0u ||
        queue_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        !dma_buffer_has_range(queue_memory, queue_memory->length) ||
        !queue_config_matches_memory(queue, queue_memory, queue_config) ||
        !dma_buffer_has_range(header_memory,
                              (uint32_t)sizeof(nus_virtio_blk_request_header)) ||
        !dma_buffer_has_range(data_memory, data_length) ||
        !dma_buffer_has_range(status_memory, 1u) ||
        nus_dma_buffers_disjoint(queue_memory, header_memory) != 1 ||
        nus_dma_buffers_disjoint(queue_memory, data_memory) != 1 ||
        nus_dma_buffers_disjoint(queue_memory, status_memory) != 1 ||
        nus_dma_buffers_disjoint(header_memory, data_memory) != 1 ||
        nus_dma_buffers_disjoint(header_memory, status_memory) != 1 ||
        nus_dma_buffers_disjoint(data_memory, status_memory) != 1) return -3;
    header_cpu = (uint8_t *)header_memory->virtual_address;
    status_cpu = (uint8_t *)status_memory->virtual_address;
    if (nus_virtio_blk_prepare_rw(
            operation, sector, data_length, capacity_sectors,
            header_memory->physical_address, data_memory->physical_address,
            status_memory->physical_address, status_cpu, request) != 0)
        return -4;
    memcpy(header_cpu, &request->header,
           sizeof(nus_virtio_blk_request_header));

    if (nus_dma_buffer_sync_for_device(
            header_memory, 0u, (uint32_t)sizeof(nus_virtio_blk_request_header),
            NUS_DMA_TO_DEVICE, sync_ops, sync_context) != 0) return -5;
    if (nus_dma_buffer_sync_for_device(
            data_memory, 0u, data_length,
            operation == NUS_VIRTIO_BLK_T_IN
                ? NUS_DMA_FROM_DEVICE : NUS_DMA_TO_DEVICE,
            sync_ops, sync_context) != 0) return -6;
    if (nus_dma_buffer_sync_for_device(
            status_memory, 0u, 1u, NUS_DMA_FROM_DEVICE,
            sync_ops, sync_context) != 0) return -7;
    if (nus_virtio_descriptor_chain_allocate(
            pool, request->segments, request->segment_count, &head) != 0)
        return -9;
    if (nus_virtio_split_queue_submit(queue, head) != 0) {
        (void)nus_virtio_descriptor_chain_release(pool, head);
        return -10;
    }
    request->descriptor_head = head;
    request->submitted = 1u;

    /* Sync after descriptor and available-ring publication, before doorbell. */
    if (nus_virtio_blk_notify_pending(
            queue, queue_memory, sync_ops, sync_context, notify, queue_config) != 0)
        return -11;
    return 0;
}

int nus_virtio_blk_notify_pending(
    nus_virtio_split_queue *queue,
    const nus_dma_buffer *queue_memory,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    const nus_virtio_notify_io *notify,
    const nus_virtio_pci_queue_config *queue_config) {
    if (queue == NULL || queue_memory == NULL || sync_ops == NULL ||
        notify == NULL || queue_config == NULL) return -1;
    if (!dma_buffer_has_range(queue_memory, queue_memory->length) ||
        queue_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        !nus_virtio_split_queue_matches_memory(queue, queue_memory)) return -2;
    if (nus_dma_buffer_sync_for_device(
            queue_memory, 0u, queue_memory->length,
            NUS_DMA_BIDIRECTIONAL, sync_ops, sync_context) != 0) return -3;
    return nus_virtio_pci_notify_queue(notify, queue_config);
}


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
    const nus_virtio_pci_queue_config *queue_config) {
    uint8_t *header_cpu;
    uint8_t *status_cpu;
    uint16_t head;
    int flush_supported;

    if (queue == NULL || pool == NULL || request == NULL || common == NULL ||
        sync_ops == NULL || notify == NULL || queue_config == NULL)
        return -1;
    if (pool->queue != queue || queue->descriptors == NULL ||
        request->submitted != 0u) return -2;
    flush_supported = nus_virtio_pci_has_negotiated_feature(
        common, NUS_VIRTIO_BLK_F_FLUSH);
    if (flush_supported != 1) return -4;
    if (queue_memory == NULL || header_memory == NULL || status_memory == NULL ||
        queue_memory->length == 0u ||
        queue_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        !dma_buffer_has_range(queue_memory, queue_memory->length) ||
        !queue_config_matches_memory(queue, queue_memory, queue_config) ||
        !dma_buffer_has_range(header_memory,
            (uint32_t)sizeof(nus_virtio_blk_request_header)) ||
        !dma_buffer_has_range(status_memory, 1u) ||
        nus_dma_buffers_disjoint(queue_memory, header_memory) != 1 ||
        nus_dma_buffers_disjoint(queue_memory, status_memory) != 1 ||
        nus_dma_buffers_disjoint(header_memory, status_memory) != 1) return -3;

    header_cpu = (uint8_t *)header_memory->virtual_address;
    status_cpu = (uint8_t *)status_memory->virtual_address;
    if (nus_virtio_blk_prepare_flush(
            1u, header_memory->physical_address,
            status_memory->physical_address, status_cpu, request) != 0)
        return -4;
    memcpy(header_cpu, &request->header,
           sizeof(nus_virtio_blk_request_header));
    if (nus_dma_buffer_sync_for_device(
            header_memory, 0u,
            (uint32_t)sizeof(nus_virtio_blk_request_header),
            NUS_DMA_TO_DEVICE, sync_ops, sync_context) != 0) return -5;
    if (nus_dma_buffer_sync_for_device(
            status_memory, 0u, 1u, NUS_DMA_FROM_DEVICE,
            sync_ops, sync_context) != 0) return -6;
    if (nus_virtio_descriptor_chain_allocate(
            pool, request->segments, request->segment_count, &head) != 0)
        return -7;
    if (nus_virtio_split_queue_submit(queue, head) != 0) {
        (void)nus_virtio_descriptor_chain_release(pool, head);
        return -8;
    }
    request->descriptor_head = head;
    request->submitted = 1u;
    if (nus_virtio_blk_notify_pending(
            queue, queue_memory, sync_ops, sync_context, notify, queue_config) != 0)
        return -9;
    return 0;
}

int nus_virtio_blk_complete_dma(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    nus_virtio_blk_request *request,
    const nus_dma_buffer *queue_memory,
    const nus_dma_buffer *status_memory,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    uint8_t *device_status) {
    nus_virtio_queue_completion preview;
    nus_virtio_queue_completion completion;
    int result;

    if (queue == NULL || pool == NULL || request == NULL ||
        sync_ops == NULL || device_status == NULL ||
        request->submitted == 0u) return -1;
    if (queue_memory == NULL || status_memory == NULL ||
        queue_memory->length == 0u ||
        queue_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        !dma_buffer_has_range(queue_memory, queue_memory->length) ||
        !nus_virtio_split_queue_matches_memory(queue, queue_memory) ||
        !dma_buffer_has_range(status_memory, 1u)) return -2;
    {
        uint16_t status_segment_index =
            request->operation == NUS_VIRTIO_BLK_T_FLUSH ? 1u : 2u;
        if (request->status == NULL ||
            status_memory->virtual_address != (uintptr_t)request->status ||
            status_memory->physical_address !=
                request->segments[status_segment_index].address) return -9;
    }
    /* This convenience API serializes one request per queue so it cannot
       consume another request's completion without a dispatch table. */
    if (queue->outstanding != 1u) return -3;

    /*
     * Validate the pending used entry before consuming it. A mismatched ID or
     * length must remain queued so the caller can diagnose/retry safely.
     */
    result = nus_virtio_split_queue_peek_used(queue, &preview);
    if (result != 0) return result;
    if (preview.descriptor_head != request->descriptor_head) return -6;
    if (preview.length != (request->operation == NUS_VIRTIO_BLK_T_IN
            ? request->data_length + 1u : 1u)) return -7;

    if (nus_dma_buffer_sync_for_cpu(
            queue_memory, 0u, queue_memory->length,
            NUS_DMA_BIDIRECTIONAL, sync_ops, sync_context) != 0) return -4;
    /* Sync status before consuming the used entry; a sync error is retryable. */
    if (nus_dma_buffer_sync_for_cpu(
            status_memory, 0u, 1u, NUS_DMA_FROM_DEVICE,
            sync_ops, sync_context) != 0) return -5;
    result = nus_virtio_split_queue_pop_used(queue, &completion);
    if (result != 0) return result;
    if (completion.descriptor_head != preview.descriptor_head ||
        completion.length != preview.length) return -8;
    return nus_virtio_blk_reclaim(pool, request, &completion, device_status);
}


int nus_virtio_blk_complete_next_dma(
    nus_virtio_split_queue *queue,
    nus_virtio_descriptor_pool *pool,
    const nus_virtio_blk_completion_slot *slots,
    uint16_t slot_count,
    const nus_dma_buffer *queue_memory,
    const nus_dma_sync_ops *sync_ops,
    void *sync_context,
    uint16_t *completed_slot,
    uint8_t *device_status) {
    nus_virtio_queue_completion preview;
    nus_virtio_queue_completion consumed;
    const nus_virtio_blk_request *matched_request;
    const nus_dma_buffer *matched_status;
    const nus_dma_buffer *matched_data;
    uint16_t matched_index = 0u;
    uint16_t matches = 0u;
    uint16_t i;
    uint32_t expected_length;
    uint16_t status_segment_index;
    int result;

    if (queue == NULL || pool == NULL || slots == NULL || slot_count == 0u ||
        queue_memory == NULL || sync_ops == NULL || completed_slot == NULL ||
        device_status == NULL || pool->queue != queue) return -1;
    if (!dma_buffer_has_range(queue_memory, queue_memory->length) ||
        queue_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES) return -2;
    if (nus_dma_buffer_sync_for_cpu(
            queue_memory, 0u, queue_memory->length,
            NUS_DMA_BIDIRECTIONAL, sync_ops, sync_context) != 0) return -3;

    result = nus_virtio_split_queue_peek_used(queue, &preview);
    if (result != 0) return result;

    matched_request = NULL;
    matched_status = NULL;
    matched_data = NULL;
    for (i = 0u; i < slot_count; ++i) {
        nus_virtio_blk_request *candidate = slots[i].request;
        if (candidate == NULL || candidate->submitted == 0u ||
            candidate->descriptor_head != preview.descriptor_head) continue;
        matched_request = candidate;
        matched_status = slots[i].status_memory;
        matched_data = slots[i].data_memory;
        matched_index = i;
        ++matches;
    }
    if (matches != 1u || matched_request == NULL || matched_status == NULL)
        return -4;
    status_segment_index = matched_request->operation == NUS_VIRTIO_BLK_T_FLUSH
        ? 1u : 2u;
    if (matched_request->status == NULL ||
        !dma_buffer_has_range(matched_status, 1u) ||
        matched_status->virtual_address != (uintptr_t)matched_request->status ||
        matched_status->physical_address !=
            matched_request->segments[status_segment_index].address)
        return -5;

    expected_length = matched_request->operation == NUS_VIRTIO_BLK_T_IN
        ? matched_request->data_length + 1u : 1u;
    if (preview.length != expected_length) return -6;
    if (matched_request->operation == NUS_VIRTIO_BLK_T_IN) {
        if (matched_data == NULL ||
            !dma_buffer_has_range(matched_data, matched_request->data_length) ||
            matched_data->physical_address != matched_request->segments[1].address)
            return -7;
        if (nus_dma_buffer_sync_for_cpu(
                matched_data, 0u, matched_request->data_length,
                NUS_DMA_FROM_DEVICE, sync_ops, sync_context) != 0) return -8;
    }
    if (nus_dma_buffer_sync_for_cpu(
            matched_status, 0u, 1u, NUS_DMA_FROM_DEVICE,
            sync_ops, sync_context) != 0) return -9;

    result = nus_virtio_split_queue_pop_used(queue, &consumed);
    if (result != 0) return result;
    if (consumed.descriptor_head != preview.descriptor_head ||
        consumed.length != preview.length) return -10;

    result = nus_virtio_blk_reclaim(
        pool, (nus_virtio_blk_request *)matched_request,
        &consumed, device_status);
    if (result != 0) return result;
    *completed_slot = matched_index;
    return 0;
}
