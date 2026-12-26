#include "virtio-block-device.h"

#include <limits.h>
#include <string.h>

static int block_request_wait(
    nus_virtio_blk_block_device *context,
    uint8_t *device_status) {
    uint16_t completed_slot = UINT16_MAX;
    int waited = nus_virtio_blk_wait_complete_next_dma(
        context->queue, context->pool,
        &context->completion_slot, 1u,
        &context->queue_memory, &context->sync_ops,
        context->sync_context, context->read_clock,
        context->yield, context->wait_context,
        context->timeout_ticks, &completed_slot, device_status);

    if (waited != 0 || completed_slot != 0u) {
        /* A request may still own descriptors or be visible to device DMA. */
        context->state = NUS_VIRTIO_BLK_DEVICE_FAULTED;
        return -1;
    }
    context->state = NUS_VIRTIO_BLK_DEVICE_READY;
    return *device_status == NUS_VIRTIO_BLK_S_OK ? 0 : -1;
}

static int retry_doorbell_if_published(
    nus_virtio_blk_block_device *context,
    int submit_result) {
    if (submit_result == -11) {
        if (nus_virtio_blk_notify_pending(
                context->queue, &context->queue_memory,
                &context->sync_ops, context->sync_context,
                &context->notify, &context->queue_config) == 0)
            return 0;
        context->state = NUS_VIRTIO_BLK_DEVICE_FAULTED;
        return -1;
    }
    if (submit_result != 0) {
        if (context->request.submitted != 0u)
            context->state = NUS_VIRTIO_BLK_DEVICE_FAULTED;
        return -1;
    }
    return 0;
}

static int virtual_ranges_overlap(
    uintptr_t first, size_t first_bytes,
    uintptr_t second, size_t second_bytes) {
    if (first_bytes > UINTPTR_MAX - first ||
        second_bytes > UINTPTR_MAX - second)
        return 1;
    return first < second + second_bytes &&
           second < first + first_bytes;
}

static int caller_buffer_disjoint(
    const nus_virtio_blk_block_device *context,
    const void *buffer, size_t bytes) {
    const uintptr_t address = (uintptr_t)buffer;
    const nus_dma_buffer *dma[4] = {
        &context->queue_memory, &context->header_memory,
        &context->data_memory, &context->status_memory
    };

    if (buffer == NULL || bytes == 0u ||
        bytes > UINTPTR_MAX - address ||
        virtual_ranges_overlap(address, bytes,
                               (uintptr_t)context, sizeof(*context)))
        return 0;
    for (size_t i = 0u; i < 4u; ++i) {
        if (virtual_ranges_overlap(
                address, bytes, dma[i]->virtual_address, dma[i]->length))
            return 0;
    }
    return 1;
}

static int virtio_block_transfer(
    void *opaque, uint64_t lba, uint64_t block_count,
    void *buffer, int operation) {
    nus_virtio_blk_block_device *context =
        (nus_virtio_blk_block_device *)opaque;
    uint64_t bytes;
    uint8_t device_status = NUS_VIRTIO_BLK_STATUS_PENDING;
    int submitted;

    if (context == NULL || buffer == NULL || block_count == 0u ||
        context->state != NUS_VIRTIO_BLK_DEVICE_READY)
        return -1;
    if (block_count > UINT32_MAX / NUS_VIRTIO_BLK_SECTOR_SIZE)
        return -1;
    bytes = block_count * NUS_VIRTIO_BLK_SECTOR_SIZE;
    if (bytes > context->data_memory.length || bytes > UINT32_MAX ||
        !caller_buffer_disjoint(context, buffer, (size_t)bytes))
        return -1;
    if (lba >= context->capacity_sectors ||
        block_count > context->capacity_sectors - lba)
        return -1;

    if (operation == NUS_VIRTIO_BLK_T_OUT)
        memcpy((void *)context->data_memory.virtual_address, buffer,
               (size_t)bytes);

    context->completion_slot.request = &context->request;
    context->completion_slot.status_memory = &context->status_memory;
    context->completion_slot.data_memory =
        operation == NUS_VIRTIO_BLK_T_IN ? &context->data_memory : NULL;

    submitted = nus_virtio_blk_submit_dma(
        context->queue, context->pool, &context->request,
        &context->queue_memory, &context->header_memory,
        &context->data_memory, &context->status_memory,
        (uint32_t)operation, lba, (uint32_t)bytes,
        context->capacity_sectors, &context->sync_ops,
        context->sync_context, &context->notify,
        &context->queue_config);
    if (retry_doorbell_if_published(context, submitted) != 0)
        return -1;

    context->state = NUS_VIRTIO_BLK_DEVICE_BUSY;
    if (block_request_wait(context, &device_status) != 0)
        return -1;

    if (operation == NUS_VIRTIO_BLK_T_IN)
        memcpy(buffer, (const void *)context->data_memory.virtual_address,
               (size_t)bytes);
    return 0;
}

static int virtio_block_read(
    void *opaque, uint64_t lba, uint64_t block_count, void *buffer) {
    return virtio_block_transfer(
        opaque, lba, block_count, buffer, NUS_VIRTIO_BLK_T_IN);
}

static int virtio_block_write(
    void *opaque, uint64_t lba, uint64_t block_count, const void *buffer) {
    return virtio_block_transfer(
        opaque, lba, block_count, (void *)buffer, NUS_VIRTIO_BLK_T_OUT);
}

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
    uint64_t timeout_ticks) {
    uint32_t required_queue_bytes = 0u;

    if (context == NULL || device == NULL || queue == NULL || pool == NULL ||
        queue_memory == NULL || header_memory == NULL || data_memory == NULL ||
        status_memory == NULL || common == NULL || sync_ops == NULL ||
        notify == NULL || queue_config == NULL || read_clock == NULL ||
        yield == NULL || capacity_sectors == 0u || timeout_ticks == 0u ||
        timeout_ticks > (uint64_t)INT64_MAX)
        return -1;
    if (pool->queue != queue || queue->outstanding != 0u ||
        queue->queue_size == 0u ||
        queue_config->queue_index != 0u ||
        queue_config->queue_size != queue->queue_size ||
        common->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH ||
        common->read == NULL || common->write == NULL ||
        notify->write == NULL || notify->write_barrier == NULL ||
        sync_ops->sync_for_device == NULL || sync_ops->sync_for_cpu == NULL)
        return -2;
    if (nus_virtio_split_queue_required_bytes(
            queue->queue_size, &required_queue_bytes) != 0 ||
        queue_memory->length < required_queue_bytes ||
        queue_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        header_memory->length < sizeof(nus_virtio_blk_request_header) ||
        status_memory->length < 1u ||
        data_memory->length < NUS_VIRTIO_BLK_SECTOR_SIZE ||
        data_memory->length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        nus_virtio_split_queue_matches_memory(queue, queue_memory) != 1 ||
        nus_dma_buffers_disjoint(queue_memory, header_memory) != 1 ||
        nus_dma_buffers_disjoint(queue_memory, data_memory) != 1 ||
        nus_dma_buffers_disjoint(queue_memory, status_memory) != 1 ||
        nus_dma_buffers_disjoint(header_memory, data_memory) != 1 ||
        nus_dma_buffers_disjoint(header_memory, status_memory) != 1 ||
        nus_dma_buffers_disjoint(data_memory, status_memory) != 1)
        return -3;

    memset(context, 0, sizeof(*context));
    context->queue = queue;
    context->pool = pool;
    context->queue_memory = *queue_memory;
    context->header_memory = *header_memory;
    context->data_memory = *data_memory;
    context->status_memory = *status_memory;
    context->common = *common;
    context->sync_ops = *sync_ops;
    context->sync_context = sync_context;
    context->notify = *notify;
    context->queue_config = *queue_config;
    context->read_clock = read_clock;
    context->yield = yield;
    context->wait_context = wait_context;
    context->capacity_sectors = capacity_sectors;
    context->timeout_ticks = timeout_ticks;
    context->completion_slot.request = &context->request;
    context->completion_slot.status_memory = &context->status_memory;
    context->completion_slot.data_memory = &context->data_memory;
    context->state = NUS_VIRTIO_BLK_DEVICE_READY;

    *device = (nus_block_device){
        context, capacity_sectors, NUS_VIRTIO_BLK_SECTOR_SIZE,
        virtio_block_read, virtio_block_write
    };
    return 0;
}

int nus_virtio_blk_block_device_flush(void *opaque) {
    nus_virtio_blk_block_device *context =
        (nus_virtio_blk_block_device *)opaque;
    uint8_t device_status = NUS_VIRTIO_BLK_STATUS_PENDING;
    int submitted;

    if (context == NULL || context->state != NUS_VIRTIO_BLK_DEVICE_READY)
        return -1;

    context->completion_slot.request = &context->request;
    context->completion_slot.status_memory = &context->status_memory;
    context->completion_slot.data_memory = NULL;

    submitted = nus_virtio_blk_submit_flush_dma(
        context->queue, context->pool, &context->request,
        &context->queue_memory, &context->header_memory,
        &context->status_memory, &context->common,
        &context->sync_ops, context->sync_context,
        &context->notify, &context->queue_config);
    if (retry_doorbell_if_published(context, submitted) != 0)
        return -1;

    context->state = NUS_VIRTIO_BLK_DEVICE_BUSY;
    return block_request_wait(context, &device_status);
}

int nus_virtio_blk_block_device_is_faulted(
    const nus_virtio_blk_block_device *context) {
    if (context == NULL) return -1;
    return context->state == NUS_VIRTIO_BLK_DEVICE_FAULTED ? 1 : 0;
}
