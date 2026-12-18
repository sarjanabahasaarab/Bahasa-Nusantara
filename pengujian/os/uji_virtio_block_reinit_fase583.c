/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block-reinit.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int barrier_ok(void *context) {
    (void)context;
    return 0;
}

int main(void) {
    nus_virtio_blk_recovery_guard guard;
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_queue_ops ops = { barrier_ok, barrier_ok };
    nus_dma_buffer memory;
    uint16_t owners[8];
    uint32_t bytes = 0u;
    void *allocation = NULL;

    memset(&queue, 0, sizeof(queue));
    memset(&pool, 0, sizeof(pool));
    assert(nus_virtio_split_queue_required_bytes(8u, &bytes) == 0);
    assert(bytes != 0u);
    assert(posix_memalign(&allocation, 16u, bytes) == 0);
    memset(allocation, 0xA5, bytes);

    memory.virtual_address = (uintptr_t)allocation;
    memory.physical_address = UINT64_C(0x100000);
    memory.length = bytes;

    assert(nus_virtio_blk_recovery_init(&guard, 1u) == 0);
    assert(nus_virtio_blk_reinitialize_after_quiescence(
        &guard, &memory, 8u, &ops, NULL, owners, 8u, &queue, &pool) == -2);

    assert(nus_virtio_blk_recovery_mark_timeout(&guard) == 0);
    assert(nus_virtio_blk_recovery_confirm_quiesced(
        &guard, 1u, 1u, 1u, 1u) == 0);
    assert(nus_virtio_blk_reinitialize_after_quiescence(
        &guard, &memory, 8u, &ops, NULL, owners, 8u, &queue, &pool) == 0);

    assert(queue.outstanding == 0u);
    assert(queue.last_used_index == 0u);
    assert(pool.queue == &queue);
    assert(pool.owner_count == 8u);
    for (unsigned i = 0u; i < 8u; ++i) {
        assert(owners[i] == NUS_VIRTIO_DESC_OWNER_FREE);
        assert(queue.descriptors[i].address == 0u);
        assert(queue.descriptors[i].length == 0u);
        assert(queue.descriptors[i].flags == 0u);
        assert(queue.descriptors[i].next == 0u);
    }

    /* A descriptor chain can be allocated after the safe reinitialization. */
    {
        nus_virtio_segment segment = { UINT64_C(0x200000), 512u, 0u };
        uint16_t head = NUS_VIRTIO_DESC_OWNER_FREE;
        assert(nus_virtio_descriptor_chain_allocate(
            &pool, &segment, 1u, &head) == 0);
        assert(head < 8u);
    }

    free(allocation);
    puts("[LULUS] Phase 583 quiesced queue/descriptor reinitialization");
    return 0;
}
