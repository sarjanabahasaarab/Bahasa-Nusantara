/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct barrier_state {
    unsigned int writes;
    unsigned int reads;
    int fail_write;
} barrier_state;

static int write_barrier(void *context) {
    barrier_state *state = (barrier_state *)context;
    state->writes++;
    return state->fail_write;
}

static int read_barrier(void *context) {
    barrier_state *state = (barrier_state *)context;
    state->reads++;
    return 0;
}

int main(void) {
    _Alignas(16) static uint8_t queue_memory[256];
    nus_dma_buffer dma;
    nus_virtio_queue_ops queue_ops = { write_barrier, read_barrier };
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_blk_request request;
    nus_virtio_queue_completion completion;
    uint16_t owners[8];
    uint8_t status = 0u;
    uint8_t device_status = 0xFFu;
    uint16_t head;
    barrier_state barriers;

    memset(&dma, 0, sizeof(dma));
    memset(&queue, 0, sizeof(queue));
    memset(&pool, 0, sizeof(pool));
    memset(&request, 0, sizeof(request));
    memset(&barriers, 0, sizeof(barriers));
    dma.physical_address = UINT64_C(0x400000);
    dma.virtual_address = (uintptr_t)queue_memory;
    dma.length = sizeof(queue_memory);

    assert(nus_virtio_split_queue_init(
        &dma, 8u, &queue_ops, &barriers, &queue) == 0);
    assert(nus_virtio_descriptor_pool_init(&queue, owners, 8u, &pool) == 0);

    assert(nus_virtio_blk_submit_rw(
        &queue, &pool, &request, NUS_VIRTIO_BLK_T_IN,
        4u, 1024u, 4096u, UINT64_C(0x1000), UINT64_C(0x2000),
        UINT64_C(0x3000), &status) == 0);
    assert(request.submitted == 1u);
    assert(request.descriptor_head < 8u);
    assert(queue.outstanding == 1u);
    assert(*queue.available_index == 1u);
    head = request.descriptor_head;
    assert(queue.descriptors[head].address == UINT64_C(0x1000));
    assert((queue.descriptors[head].flags & NUS_VIRTIO_DESC_F_NEXT) != 0u);
    assert(barriers.writes == 1u);

    /* Simulate a device completing a two-sector READ. */
    status = NUS_VIRTIO_BLK_S_OK;
    queue.used_ring[0].id = head;
    queue.used_ring[0].length = 1025u;
    *queue.used_index = 1u;
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == 0);
    assert(nus_virtio_blk_reclaim(
        &pool, &request, &completion, &device_status) == 0);
    assert(device_status == NUS_VIRTIO_BLK_S_OK);
    assert(request.submitted == 0u);
    assert(request.descriptor_head == NUS_VIRTIO_DESC_OWNER_FREE);
    assert(queue.outstanding == 0u);
    assert(nus_virtio_descriptor_chain_release(&pool, head) == -2);

    /* WRITE completion reports only the one-byte status payload. */
    assert(nus_virtio_blk_submit_rw(
        &queue, &pool, &request, NUS_VIRTIO_BLK_T_OUT,
        8u, 512u, 4096u, UINT64_C(0x4000), UINT64_C(0x5000),
        UINT64_C(0x6000), &status) == 0);
    head = request.descriptor_head;
    assert(queue.descriptors[queue.descriptors[head].next].flags == 0u);
    status = NUS_VIRTIO_BLK_S_IOERR;
    queue.used_ring[1].id = head;
    queue.used_ring[1].length = 1u;
    *queue.used_index = 2u;
    assert(nus_virtio_split_queue_pop_used(&queue, &completion) == 0);
    assert(nus_virtio_blk_reclaim(
        &pool, &request, &completion, &device_status) == 0);
    assert(device_status == NUS_VIRTIO_BLK_S_IOERR);

    /* A failed queue barrier must roll back the allocated descriptor chain. */
    barriers.fail_write = 1;
    assert(nus_virtio_blk_submit_rw(
        &queue, &pool, &request, NUS_VIRTIO_BLK_T_IN,
        0u, 512u, 4096u, UINT64_C(0x7000), UINT64_C(0x8000),
        UINT64_C(0x9000), &status) == -6);
    assert(request.submitted == 0u);
    assert(queue.outstanding == 0u);
    for (head = 0u; head < 8u; ++head)
        assert(owners[head] == NUS_VIRTIO_DESC_OWNER_FREE);

    puts("[LULUS] Phase 547 VirtIO Block queue submit/reclaim");
    return 0;
}
