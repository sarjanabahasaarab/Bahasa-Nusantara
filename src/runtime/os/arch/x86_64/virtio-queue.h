#ifndef NUSANTARA_X86_64_VIRTIO_QUEUE_H
#define NUSANTARA_X86_64_VIRTIO_QUEUE_H

#include <stdint.h>
#include "dma-buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_QUEUE_MAX_SIZE 32768u

typedef struct nus_virtio_split_descriptor {
    uint64_t address;
    uint32_t length;
    uint16_t flags;
    uint16_t next;
} nus_virtio_split_descriptor;

typedef struct nus_virtio_used_element {
    uint32_t id;
    uint32_t length;
} nus_virtio_used_element;

typedef int (*nus_virtio_queue_barrier_fn)(void *context);

typedef struct nus_virtio_queue_ops {
    /* Must provide the platform's DMA-visible write/read ordering barriers. */
    nus_virtio_queue_barrier_fn write_barrier;
    nus_virtio_queue_barrier_fn read_barrier;
} nus_virtio_queue_ops;

typedef struct nus_virtio_split_queue {
    nus_virtio_split_descriptor *descriptors;
    volatile uint16_t *available_flags;
    volatile uint16_t *available_index;
    volatile uint16_t *available_ring;
    volatile uint16_t *used_flags;
    volatile uint16_t *used_index;
    volatile nus_virtio_used_element *used_ring;
    uint16_t queue_size;
    uint16_t last_used_index;
    uint16_t outstanding;
    uint64_t dma_physical_address;
    uintptr_t dma_virtual_address;
    uint32_t dma_length;
    const nus_virtio_queue_ops *ops;
    void *context;
} nus_virtio_split_queue;

typedef struct nus_virtio_queue_completion {
    uint32_t descriptor_head;
    uint32_t length;
} nus_virtio_queue_completion;

/* Calculate the bytes required for a legacy split ring without EVENT_IDX. */
int nus_virtio_split_queue_required_bytes(uint16_t queue_size, uint32_t *bytes);

/*
 * Bind a caller-provided DMA allocation to a split queue. The caller remains
 * responsible for configuring the device's queue addresses/size and notifying
 * it. This routine does not allocate descriptors or perform device I/O.
 */
int nus_virtio_split_queue_init(const nus_dma_buffer *memory,
                                uint16_t queue_size,
                                const nus_virtio_queue_ops *ops,
                                void *context,
                                nus_virtio_split_queue *queue);

/* Confirm that a supplied DMA buffer is the exact allocation bound to queue. */
int nus_virtio_split_queue_matches_memory(
    const nus_virtio_split_queue *queue, const nus_dma_buffer *memory);

/* Publish a descriptor-chain head to the available ring. */
int nus_virtio_split_queue_submit(nus_virtio_split_queue *queue,
                                  uint16_t descriptor_head);

/* Inspect the next used-ring entry without consuming it; returns 1 when empty. */
int nus_virtio_split_queue_peek_used(nus_virtio_split_queue *queue,
                                     nus_virtio_queue_completion *completion);

/* Consume one used-ring entry; returns 1 when empty, 0 on completion. */
int nus_virtio_split_queue_pop_used(nus_virtio_split_queue *queue,
                                    nus_virtio_queue_completion *completion);

#ifdef __cplusplus
}
#endif
#endif
