#include "virtio-block-dma-resources.h"
#include "virtio-block.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int buffer_empty(const nus_dma_buffer *b) {
    return b && b->physical_address == 0u &&
        b->virtual_address == (uintptr_t)0u && b->length == 0u &&
        b->allocator_token == NULL;
}
static int resource_empty(const nus_virtio_blk_dma_resources *r) {
    return r && r->state == NUS_VIRTIO_BLK_DMA_RESOURCES_EMPTY &&
        buffer_empty(&r->queue_memory) && buffer_empty(&r->header_memory) &&
        buffer_empty(&r->data_memory) && buffer_empty(&r->status_memory) &&
        r->queue.descriptors == NULL && r->descriptor_pool.queue == NULL &&
        r->queue_config.queue_size == 0u;
}
static int release_preconfigured(nus_virtio_blk_dma_resources *r,
                                 nus_dma_release_fn release, void *ctx) {
    int failed = 0;
    memset(&r->queue, 0, sizeof(r->queue));
    memset(&r->descriptor_pool, 0, sizeof(r->descriptor_pool));
    if (nus_dma_buffer_release(release, ctx, &r->status_memory) != 0) failed = 1;
    if (nus_dma_buffer_release(release, ctx, &r->data_memory) != 0) failed = 1;
    if (nus_dma_buffer_release(release, ctx, &r->header_memory) != 0) failed = 1;
    if (nus_dma_buffer_release(release, ctx, &r->queue_memory) != 0) failed = 1;
    if (failed) {
        r->state = NUS_VIRTIO_BLK_DMA_RESOURCES_FAULTED;
        return -1;
    }
    memset(&r->queue_config, 0, sizeof(r->queue_config));
    r->state = NUS_VIRTIO_BLK_DMA_RESOURCES_EMPTY;
    return 0;
}
int nus_virtio_blk_dma_resources_validate(
    const nus_virtio_blk_dma_resources *r) {
    uint32_t required = 0u;
    uint32_t descriptor_bytes;
    uint32_t available_bytes;
    uint32_t used_offset;
    if (!r || r->state != NUS_VIRTIO_BLK_DMA_RESOURCES_READY ||
        !r->queue_memory.physical_address || !r->header_memory.physical_address ||
        !r->data_memory.physical_address || !r->status_memory.physical_address)
        return 0;
    if (nus_dma_buffers_disjoint(&r->queue_memory, &r->header_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->queue_memory, &r->data_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->queue_memory, &r->status_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->header_memory, &r->data_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->header_memory, &r->status_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->data_memory, &r->status_memory) != 1)
        return 0;
    if (nus_virtio_split_queue_required_bytes(
            r->queue.queue_size, &required) != 0 ||
        r->queue_memory.length < required ||
        nus_virtio_split_queue_matches_memory(&r->queue, &r->queue_memory) != 1)
        return 0;
    descriptor_bytes = (uint32_t)r->queue.queue_size * 16u;
    available_bytes = 4u + (uint32_t)r->queue.queue_size * 2u;
    used_offset = (descriptor_bytes + available_bytes + 3u) & ~3u;
    if (r->descriptor_pool.queue != &r->queue ||
        r->descriptor_pool.owner_count != r->queue.queue_size ||
        r->queue_config.queue_size != r->queue.queue_size ||
        r->queue_config.descriptor_address != r->queue_memory.physical_address ||
        r->queue_config.available_address !=
            r->queue_memory.physical_address + descriptor_bytes ||
        r->queue_config.used_address !=
            r->queue_memory.physical_address + used_offset)
        return 0;
    return 1;
}
int nus_virtio_blk_dma_resources_provision(
    nus_virtio_blk_dma_resources *r,
    const nus_virtio_pci_common_io *common,
    nus_dma_allocate_fn allocate, nus_dma_release_fn release,
    void *allocator_context, uint64_t max_physical_address,
    uint16_t queue_index, uint16_t queue_size,
    uint32_t data_buffer_bytes,
    const nus_virtio_queue_ops *queue_ops, void *queue_context,
    uint16_t *descriptor_owners, uint16_t descriptor_owner_capacity) {
    nus_dma_constraints c;
    uint32_t queue_bytes = 0u;
    if (!resource_empty(r) || !common ||
        common->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH ||
        !common->read || !common->write || !allocate || !release ||
        !queue_ops || !descriptor_owners || queue_size == 0u ||
        descriptor_owner_capacity < queue_size ||
        data_buffer_bytes < 512u ||
        data_buffer_bytes > NUS_DMA_MAX_ALLOCATION_BYTES)
        return -1;
    if (nus_virtio_split_queue_required_bytes(queue_size, &queue_bytes) != 0)
        return -2;
    c = (nus_dma_constraints){queue_bytes, 16u, 0u, max_physical_address};
    if (nus_dma_buffer_acquire(&c, allocate, release, allocator_context,
                               &r->queue_memory) != 0) goto fail_before_config;
    c = (nus_dma_constraints){(uint32_t)sizeof(nus_virtio_blk_request_header),
                              16u, 0u, max_physical_address};
    if (nus_dma_buffer_acquire(&c, allocate, release, allocator_context,
                               &r->header_memory) != 0) goto fail_before_config;
    c = (nus_dma_constraints){data_buffer_bytes, 16u, 0u, max_physical_address};
    if (nus_dma_buffer_acquire(&c, allocate, release, allocator_context,
                               &r->data_memory) != 0) goto fail_before_config;
    c = (nus_dma_constraints){1u, 1u, 0u, max_physical_address};
    if (nus_dma_buffer_acquire(&c, allocate, release, allocator_context,
                               &r->status_memory) != 0) goto fail_before_config;

    if (nus_dma_buffers_disjoint(&r->queue_memory, &r->header_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->queue_memory, &r->data_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->queue_memory, &r->status_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->header_memory, &r->data_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->header_memory, &r->status_memory) != 1 ||
        nus_dma_buffers_disjoint(&r->data_memory, &r->status_memory) != 1)
        goto fail_before_config;
    if (nus_virtio_split_queue_init(&r->queue_memory, queue_size,
                                    queue_ops, queue_context, &r->queue) != 0 ||
        nus_virtio_descriptor_pool_init(&r->queue, descriptor_owners,
                                         queue_size, &r->descriptor_pool) != 0)
        goto fail_before_config;

    if (nus_virtio_pci_configure_queue(
            common, queue_index, queue_size,
            r->queue_memory.physical_address,
            r->queue_memory.physical_address +
                (uint64_t)((uint32_t)queue_size * 16u),
            r->queue_memory.physical_address +
                (uint64_t)(((uint32_t)queue_size * 16u +
                            4u + (uint32_t)queue_size * 2u + 3u) & ~3u),
            &r->queue_config) != 0) {
        r->state = NUS_VIRTIO_BLK_DMA_RESOURCES_FAULTED;
        return -3;
    }
    r->state = NUS_VIRTIO_BLK_DMA_RESOURCES_READY;
    if (nus_virtio_blk_dma_resources_validate(r) != 1) {
        r->state = NUS_VIRTIO_BLK_DMA_RESOURCES_FAULTED;
        return -4;
    }
    return 0;

fail_before_config:
    (void)release_preconfigured(r, release, allocator_context);
    return -5;
}
