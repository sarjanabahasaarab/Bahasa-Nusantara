/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-descriptor-chain.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    _Alignas(16) static uint8_t ring_memory[4096];
    nus_dma_buffer dma;
    nus_virtio_queue_ops ops = { NULL, NULL };
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    uint16_t owners[8];
    uint16_t head = 0u;
    nus_virtio_segment request[3] = {
        { UINT64_C(0x100000), 16u, 0u },
        { UINT64_C(0x200000), 512u, NUS_VIRTIO_DESC_F_WRITE },
        { UINT64_C(0x300000), 1u, 0u }
    };
    nus_virtio_segment too_many[9];

    memset(&dma, 0, sizeof(dma));
    memset(&queue, 0, sizeof(queue));
    dma.physical_address = UINT64_C(0x400000);
    dma.virtual_address = (uintptr_t)ring_memory;
    dma.length = sizeof(ring_memory);
    assert(nus_virtio_split_queue_init(&dma, 8u, &ops, NULL, &queue) == -2);
    ops.write_barrier = (nus_virtio_queue_barrier_fn)1;
    ops.read_barrier = (nus_virtio_queue_barrier_fn)1;
    /* Pool tests need only the initialized descriptor storage. */
    queue.descriptors = (nus_virtio_split_descriptor *)ring_memory;
    queue.queue_size = 8u;
    queue.outstanding = 0u;
    assert(nus_virtio_descriptor_pool_init(&queue, owners, 8u, &pool) == 0);

    assert(nus_virtio_descriptor_chain_allocate(&pool, request, 3u, &head) == 0);
    assert(head < 8u);
    assert((queue.descriptors[head].flags & NUS_VIRTIO_DESC_F_NEXT) != 0u);
    assert(queue.descriptors[head].length == 16u);
    assert(queue.descriptors[queue.descriptors[head].next].length == 512u);
    assert((queue.descriptors[queue.descriptors[head].next].flags &
            NUS_VIRTIO_DESC_F_WRITE) != 0u);

    assert(nus_virtio_descriptor_chain_release(&pool, head) == 0);
    assert(owners[head] == NUS_VIRTIO_DESC_OWNER_FREE);
    assert(queue.descriptors[head].length == 0u);
    assert(nus_virtio_descriptor_chain_release(&pool, head) == -2);

    assert(nus_virtio_descriptor_chain_allocate(&pool, request, 0u, &head) == -2);
    request[1].length = 0u;
    assert(nus_virtio_descriptor_chain_allocate(&pool, request, 3u, &head) == -3);
    request[1].length = 512u;
    request[0].address = UINT64_MAX - 3u;
    request[0].length = 8u;
    assert(nus_virtio_descriptor_chain_allocate(&pool, request, 3u, &head) == -3);
    request[0].address = UINT64_C(0x100000);
    request[0].length = 16u;

    memset(too_many, 0, sizeof(too_many));
    assert(nus_virtio_descriptor_chain_allocate(&pool, too_many, 9u, &head) == -2);
    assert(nus_virtio_descriptor_chain_allocate(&pool, request, 3u, &head) == 0);
    assert(nus_virtio_descriptor_chain_allocate(&pool, request, 3u, &head) == 0);
    assert(nus_virtio_descriptor_chain_allocate(&pool, request, 3u, &head) == -4);

    puts("[LULUS] Phase 535 bounded VirtIO descriptor chains");
    return 0;
}
