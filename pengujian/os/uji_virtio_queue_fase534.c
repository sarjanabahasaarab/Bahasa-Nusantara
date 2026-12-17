/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-queue.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct barrier_record {
    unsigned int writes;
    unsigned int reads;
    int fail_write;
    int fail_read;
} barrier_record;

static int write_barrier(void *context) {
    barrier_record *record = (barrier_record *)context;
    record->writes++;
    return record->fail_write;
}

static int read_barrier(void *context) {
    barrier_record *record = (barrier_record *)context;
    record->reads++;
    return record->fail_read;
}

int main(void) {
    _Alignas(16) static uint8_t memory[4096];
    nus_dma_buffer dma;
    nus_virtio_queue_ops ops = { write_barrier, read_barrier };
    nus_virtio_split_queue queue;
    nus_virtio_queue_completion completion;
    barrier_record barriers;
    uint32_t required = 0u;
    unsigned int i;

    memset(&dma, 0, sizeof(dma));
    memset(&queue, 0, sizeof(queue));
    memset(&barriers, 0, sizeof(barriers));
    dma.physical_address = UINT64_C(0x400000);
    dma.virtual_address = (uintptr_t)memory;
    dma.length = sizeof(memory);
    memset(memory, 0xA5, sizeof(memory));

    assert(nus_virtio_split_queue_required_bytes(8u, &required) == 0);
    assert(required == 16u * 8u + 4u + 2u * 8u + 4u + 8u * 8u);
    assert(nus_virtio_split_queue_required_bytes(0u, &required) == -1);
    assert(nus_virtio_split_queue_required_bytes(3u, &required) == -1);
    assert(nus_virtio_split_queue_required_bytes(32768u, &required) == 0);
    assert(nus_virtio_split_queue_required_bytes(32769u, &required) == -1);

    assert(nus_virtio_split_queue_init(&dma, 8u, &ops, &barriers, &queue) == 0);
    assert(queue.queue_size == 8u);
    assert(*queue.available_index == 0u);
    assert(*queue.used_index == 0u);
    assert(queue.descriptors[0].address == 0u);
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == 1);
    *queue.used_index = 1u;
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == -3);
    *queue.used_index = 0u;

    for (i = 0u; i < 8u; ++i)
        assert(nus_virtio_split_queue_submit(&queue, (uint16_t)i) == 0);
    assert(queue.outstanding == 8u);
    assert(nus_virtio_split_queue_submit(&queue, 0u) == -3);
    assert(nus_virtio_split_queue_submit(&queue, 8u) == -2);
    assert(barriers.writes == 8u);

    /* Simulate device completion of two descriptors in the used ring. */
    queue.used_ring[0].id = 2u;
    queue.used_ring[0].length = 512u;
    queue.used_ring[1].id = 5u;
    queue.used_ring[1].length = 1024u;
    *queue.used_index = 2u;

    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == 0);
    assert(completion.descriptor_head == 2u && completion.length == 512u);
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == 0);
    assert(completion.descriptor_head == 5u && completion.length == 1024u);
    assert(queue.outstanding == 6u);
    assert(barriers.reads == 2u);
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == 1);

    /* Ring indices wrap naturally at uint16_t boundaries. */
    *queue.available_index = UINT16_MAX;
    queue.outstanding = 0u;
    assert(nus_virtio_split_queue_submit(&queue, 7u) == 0);
    assert(*queue.available_index == 0u);

    barriers.fail_write = 1;
    assert(nus_virtio_split_queue_submit(&queue, 1u) == -4);
    barriers.fail_write = 0;
    barriers.fail_read = 1;
    queue.used_ring[queue.last_used_index & 7u].id = 1u;
    *queue.used_index = (uint16_t)(queue.last_used_index + 1u);
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == -2);
    barriers.fail_read = 0;
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == 0);

    /* Invalid initialization metadata is rejected. */
    dma.physical_address++;
    assert(nus_virtio_split_queue_init(&dma, 8u, &ops, &barriers, &queue) == -4);
    dma.physical_address = UINT64_C(0x400000);
    dma.length = 8u;
    assert(nus_virtio_split_queue_init(&dma, 8u, &ops, &barriers, &queue) == -5);
    dma.length = sizeof(memory);
    assert(nus_virtio_split_queue_init(&dma, 8u, NULL, &barriers, &queue) == -1);

    puts("[LULUS] Phase 534 bounded VirtIO split queue contract");
    return 0;
}
