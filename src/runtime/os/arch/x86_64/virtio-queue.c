#include "virtio-queue.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int is_power_of_two(uint16_t value) {
    return value != 0u && (value & (uint16_t)(value - 1u)) == 0u;
}

static int align_up_u32(uint32_t value, uint32_t alignment, uint32_t *result) {
    uint32_t remainder;
    uint32_t addition;
    if (result == NULL || alignment == 0u) return -1;
    remainder = value % alignment;
    addition = remainder == 0u ? 0u : alignment - remainder;
    if (value > UINT32_MAX - addition) return -1;
    *result = value + addition;
    return 0;
}

int nus_virtio_split_queue_required_bytes(uint16_t queue_size, uint32_t *bytes) {
    uint32_t descriptor_bytes;
    uint32_t available_bytes;
    uint32_t used_offset;
    uint32_t used_bytes;
    uint32_t total;

    if (bytes == NULL || !is_power_of_two(queue_size) ||
        queue_size > NUS_VIRTIO_QUEUE_MAX_SIZE) return -1;

    descriptor_bytes = (uint32_t)queue_size * 16u;
    available_bytes = 4u + (uint32_t)queue_size * 2u;
    if (descriptor_bytes > UINT32_MAX - available_bytes) return -1;
    if (align_up_u32(descriptor_bytes + available_bytes, 4u, &used_offset) != 0)
        return -1;
    used_bytes = 4u + (uint32_t)queue_size * 8u;
    if (used_offset > UINT32_MAX - used_bytes) return -1;
    total = used_offset + used_bytes;
    *bytes = total;
    return 0;
}

int nus_virtio_split_queue_init(const nus_dma_buffer *memory,
                                uint16_t queue_size,
                                const nus_virtio_queue_ops *ops,
                                void *context,
                                nus_virtio_split_queue *queue) {
    uint32_t required;
    uint32_t descriptor_bytes;
    uint32_t available_bytes;
    uint32_t used_offset;
    uint8_t *base;

    if (memory == NULL || ops == NULL || queue == NULL) return -1;
    if (ops->write_barrier == NULL || ops->read_barrier == NULL) return -2;
    if (nus_virtio_split_queue_required_bytes(queue_size, &required) != 0)
        return -3;
    if (memory->virtual_address == (uintptr_t)0u ||
        (memory->virtual_address & (uintptr_t)15u) != 0u ||
        (memory->physical_address & UINT64_C(15)) != 0u) return -4;
    if (memory->length < required || memory->length > NUS_DMA_MAX_ALLOCATION_BYTES)
        return -5;
    if ((uint64_t)(required - 1u) > UINT64_MAX - memory->physical_address ||
        (uintptr_t)(required - 1u) > UINTPTR_MAX - memory->virtual_address)
        return -6;

    descriptor_bytes = (uint32_t)queue_size * 16u;
    available_bytes = 4u + (uint32_t)queue_size * 2u;
    if (align_up_u32(descriptor_bytes + available_bytes, 4u, &used_offset) != 0)
        return -7;

    base = (uint8_t *)memory->virtual_address;
    /* The device must not own this queue yet; start every ring entry at zero. */
    memset(base, 0, required);
    queue->descriptors = (nus_virtio_split_descriptor *)base;
    queue->available_flags = (volatile uint16_t *)(base + descriptor_bytes);
    queue->available_index = (volatile uint16_t *)(base + descriptor_bytes + 2u);
    queue->available_ring = (volatile uint16_t *)(base + descriptor_bytes + 4u);
    queue->used_flags = (volatile uint16_t *)(base + used_offset);
    queue->used_index = (volatile uint16_t *)(base + used_offset + 2u);
    queue->used_ring = (volatile nus_virtio_used_element *)(base + used_offset + 4u);
    queue->queue_size = queue_size;
    queue->last_used_index = *queue->used_index;
    queue->outstanding = 0u;
    queue->dma_physical_address = memory->physical_address;
    queue->dma_virtual_address = memory->virtual_address;
    queue->dma_length = memory->length;
    queue->ops = ops;
    queue->context = context;
    return 0;
}

int nus_virtio_split_queue_matches_memory(
    const nus_virtio_split_queue *queue, const nus_dma_buffer *memory) {
    uint32_t required;
    if (queue == NULL || memory == NULL || queue->descriptors == NULL ||
        nus_virtio_split_queue_required_bytes(queue->queue_size, &required) != 0)
        return 0;
    if (queue->dma_physical_address == 0u ||
        queue->dma_virtual_address == (uintptr_t)0u || queue->dma_length < required)
        return 0;
    return memory->physical_address == queue->dma_physical_address &&
           memory->virtual_address == queue->dma_virtual_address &&
           memory->length == queue->dma_length;
}

int nus_virtio_split_queue_submit(nus_virtio_split_queue *queue,
                                  uint16_t descriptor_head) {
    uint16_t index;
    if (queue == NULL || queue->ops == NULL || queue->queue_size == 0u)
        return -1;
    if (descriptor_head >= queue->queue_size) return -2;
    if (queue->outstanding >= queue->queue_size) return -3;

    index = *queue->available_index;
    queue->available_ring[index & (uint16_t)(queue->queue_size - 1u)] =
        descriptor_head;
    if (queue->ops->write_barrier(queue->context) != 0) return -4;
    *queue->available_index = (uint16_t)(index + 1u);
    queue->outstanding++;
    return 0;
}

int nus_virtio_split_queue_peek_used(nus_virtio_split_queue *queue,
                                     nus_virtio_queue_completion *completion) {
    uint16_t device_index;
    nus_virtio_used_element element;
    if (queue == NULL || completion == NULL || queue->ops == NULL ||
        queue->used_index == NULL || queue->used_ring == NULL ||
        queue->queue_size == 0u) return -1;

    device_index = *queue->used_index;
    if (device_index == queue->last_used_index) return 1;
    if ((uint16_t)(device_index - queue->last_used_index) > queue->outstanding ||
        (uint16_t)(device_index - queue->last_used_index) > queue->queue_size)
        return -3;
    if (queue->ops->read_barrier(queue->context) != 0) return -2;

    element = queue->used_ring[
        queue->last_used_index & (uint16_t)(queue->queue_size - 1u)];
    if (element.id >= queue->queue_size || queue->outstanding == 0u)
        return -3;

    completion->descriptor_head = element.id;
    completion->length = element.length;
    return 0;
}

int nus_virtio_split_queue_pop_used(nus_virtio_split_queue *queue,
                                    nus_virtio_queue_completion *completion) {
    nus_virtio_queue_completion next;
    int result;
    if (queue == NULL || completion == NULL) return -1;
    result = nus_virtio_split_queue_peek_used(queue, &next);
    if (result != 0) return result;
    queue->last_used_index = (uint16_t)(queue->last_used_index + 1u);
    queue->outstanding--;
    *completion = next;
    return 0;
}
