#ifndef NUSANTARA_X86_64_VIRTIO_DESCRIPTOR_CHAIN_H
#define NUSANTARA_X86_64_VIRTIO_DESCRIPTOR_CHAIN_H

#include <stdint.h>
#include "virtio-queue.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_DESC_F_NEXT  1u
#define NUS_VIRTIO_DESC_F_WRITE 2u
#define NUS_VIRTIO_DESC_OWNER_FREE UINT16_MAX

typedef struct nus_virtio_segment {
    uint64_t address;
    uint32_t length;
    uint16_t flags; /* NUS_VIRTIO_DESC_F_WRITE only; NEXT is managed here. */
} nus_virtio_segment;

typedef struct nus_virtio_descriptor_pool {
    nus_virtio_split_queue *queue;
    uint16_t *owner_heads;
    uint16_t owner_count;
} nus_virtio_descriptor_pool;

/*
 * owner_heads is caller-owned storage with at least queue->queue_size entries.
 * It must remain alive as long as the pool. Initialize only before submissions.
 */
int nus_virtio_descriptor_pool_init(nus_virtio_split_queue *queue,
                                    uint16_t *owner_heads,
                                    uint16_t owner_count,
                                    nus_virtio_descriptor_pool *pool);

/* Allocate and populate one bounded chain; returns its descriptor head. */
int nus_virtio_descriptor_chain_allocate(nus_virtio_descriptor_pool *pool,
                                         const nus_virtio_segment *segments,
                                         uint16_t segment_count,
                                         uint16_t *head);

/* Release exactly one complete chain after the device has completed it. */
int nus_virtio_descriptor_chain_release(nus_virtio_descriptor_pool *pool,
                                        uint16_t head);

#ifdef __cplusplus
}
#endif
#endif
