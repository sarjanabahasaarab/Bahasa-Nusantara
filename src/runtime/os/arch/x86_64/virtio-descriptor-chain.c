#include "virtio-descriptor-chain.h"

#include <stddef.h>
#include <stdint.h>

static int pool_valid(const nus_virtio_descriptor_pool *pool) {
    return pool != NULL && pool->queue != NULL &&
           pool->queue->descriptors != NULL &&
           pool->owner_heads != NULL &&
           pool->owner_count == pool->queue->queue_size &&
           pool->owner_count != 0u;
}

int nus_virtio_descriptor_pool_init(nus_virtio_split_queue *queue,
                                    uint16_t *owner_heads,
                                    uint16_t owner_count,
                                    nus_virtio_descriptor_pool *pool) {
    uint16_t i;
    if (queue == NULL || owner_heads == NULL || pool == NULL ||
        queue->descriptors == NULL || queue->queue_size == 0u ||
        owner_count != queue->queue_size) return -1;
    if (queue->outstanding != 0u) return -2;

    for (i = 0u; i < owner_count; ++i) {
        owner_heads[i] = NUS_VIRTIO_DESC_OWNER_FREE;
        queue->descriptors[i].address = 0u;
        queue->descriptors[i].length = 0u;
        queue->descriptors[i].flags = 0u;
        queue->descriptors[i].next = 0u;
    }
    pool->queue = queue;
    pool->owner_heads = owner_heads;
    pool->owner_count = owner_count;
    return 0;
}

int nus_virtio_descriptor_chain_allocate(nus_virtio_descriptor_pool *pool,
                                         const nus_virtio_segment *segments,
                                         uint16_t segment_count,
                                         uint16_t *head) {
    uint16_t free_count = 0u;
    uint16_t previous = NUS_VIRTIO_DESC_OWNER_FREE;
    uint16_t i;

    if (!pool_valid(pool) || segments == NULL || head == NULL) return -1;
    *head = NUS_VIRTIO_DESC_OWNER_FREE;
    if (segment_count == 0u || segment_count > pool->owner_count) return -2;

    for (i = 0u; i < segment_count; ++i) {
        if (segments[i].length == 0u ||
            (segments[i].flags & (uint16_t)~NUS_VIRTIO_DESC_F_WRITE) != 0u ||
            (uint64_t)(segments[i].length - 1u) >
                UINT64_MAX - segments[i].address) return -3;
    }

    for (i = 0u; i < pool->owner_count; ++i) {
        if (pool->owner_heads[i] == NUS_VIRTIO_DESC_OWNER_FREE)
            ++free_count;
    }
    if (free_count < segment_count) return -4;

    for (i = 0u; i < pool->owner_count; ++i) {
        nus_virtio_split_descriptor *descriptor;
        if (pool->owner_heads[i] != NUS_VIRTIO_DESC_OWNER_FREE) continue;

        descriptor = &pool->queue->descriptors[i];
        descriptor->address = segments[previous == NUS_VIRTIO_DESC_OWNER_FREE
                                           ? 0u : 0u].address;
        /* Segment order follows descriptor allocation order, tracked below. */
        if (*head == NUS_VIRTIO_DESC_OWNER_FREE) {
            *head = i;
            descriptor->address = segments[0].address;
            descriptor->length = segments[0].length;
            descriptor->flags = segments[0].flags;
        } else {
            uint16_t segment_index = 0u;
            uint16_t scan = *head;
            while (scan != previous) {
                scan = pool->queue->descriptors[scan].next;
                ++segment_index;
            }
            ++segment_index;
            pool->queue->descriptors[previous].flags |= NUS_VIRTIO_DESC_F_NEXT;
            pool->queue->descriptors[previous].next = i;
            descriptor->address = segments[segment_index].address;
            descriptor->length = segments[segment_index].length;
            descriptor->flags = segments[segment_index].flags;
        }
        descriptor->next = 0u;
        pool->owner_heads[i] = *head;
        previous = i;
        if (previous != NUS_VIRTIO_DESC_OWNER_FREE) {
            uint16_t used = 0u;
            uint16_t scan = *head;
            while (scan != previous) {
                scan = pool->queue->descriptors[scan].next;
                ++used;
            }
            if ((uint16_t)(used + 1u) == segment_count) break;
        }
    }
    return 0;
}

int nus_virtio_descriptor_chain_release(nus_virtio_descriptor_pool *pool,
                                        uint16_t head) {
    uint16_t cursor;
    uint16_t count = 0u;
    uint16_t i;

    if (!pool_valid(pool)) return -1;
    if (head >= pool->owner_count ||
        pool->owner_heads[head] != head) return -2;

    /* Validate the whole chain before freeing any descriptor. */
    cursor = head;
    for (;;) {
        nus_virtio_split_descriptor *descriptor;
        if (cursor >= pool->owner_count ||
            pool->owner_heads[cursor] != head ||
            count >= pool->owner_count) return -3;
        descriptor = &pool->queue->descriptors[cursor];
        ++count;
        if ((descriptor->flags & NUS_VIRTIO_DESC_F_NEXT) == 0u) break;
        cursor = descriptor->next;
    }

    cursor = head;
    for (i = 0u; i < count; ++i) {
        nus_virtio_split_descriptor *descriptor =
            &pool->queue->descriptors[cursor];
        uint16_t next = descriptor->next;
        int has_next = (descriptor->flags & NUS_VIRTIO_DESC_F_NEXT) != 0u;
        descriptor->address = 0u;
        descriptor->length = 0u;
        descriptor->flags = 0u;
        descriptor->next = 0u;
        pool->owner_heads[cursor] = NUS_VIRTIO_DESC_OWNER_FREE;
        if (has_next) cursor = next;
    }
    return 0;
}
