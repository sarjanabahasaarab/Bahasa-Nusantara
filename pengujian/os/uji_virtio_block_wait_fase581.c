/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block-wait.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_wait {
    uint64_t ticks;
    uint32_t yields;
    uint32_t syncs;
    int fail_yield;
} fake_wait;

static uint64_t clock_read(void *opaque) {
    return ((fake_wait *)opaque)->ticks;
}
static int yield_once(void *opaque) {
    fake_wait *wait = (fake_wait *)opaque;
    ++wait->yields;
    ++wait->ticks;
    return wait->fail_yield;
}
static int sync_cpu(void *opaque, uint64_t physical, uintptr_t virtual_address,
                    uint32_t length, nus_dma_direction direction) {
    fake_wait *wait = (fake_wait *)opaque;
    assert(physical != 0u && virtual_address != (uintptr_t)0u && length != 0u);
    assert(direction == NUS_DMA_BIDIRECTIONAL);
    ++wait->syncs;
    return 0;
}
static int sync_device(void *opaque, uint64_t physical, uintptr_t virtual_address,
                       uint32_t length, nus_dma_direction direction) {
    (void)opaque; (void)physical; (void)virtual_address;
    (void)length; (void)direction;
    return 0;
}
static int barrier(void *opaque) { (void)opaque; return 0; }

int main(void) {
    _Alignas(16) static uint8_t queue_bytes[256];
    nus_dma_buffer queue_dma = {
        UINT64_C(0x400000), (uintptr_t)queue_bytes, sizeof(queue_bytes), NULL
    };
    nus_virtio_queue_ops queue_ops = { barrier, barrier };
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_blk_request request;
    nus_virtio_blk_completion_slot slot;
    nus_dma_sync_ops sync_ops = { sync_device, sync_cpu };
    uint16_t owners[8];
    uint16_t completed = UINT16_MAX;
    uint8_t status = 0xA5u;
    fake_wait wait;

    memset(&queue, 0, sizeof(queue));
    memset(&pool, 0, sizeof(pool));
    memset(&request, 0, sizeof(request));
    memset(&wait, 0, sizeof(wait));
    assert(nus_virtio_split_queue_init(
        &queue_dma, 8u, &queue_ops, NULL, &queue) == 0);
    assert(nus_virtio_descriptor_pool_init(&queue, owners, 8u, &pool) == 0);
    slot.request = &request;
    slot.status_memory = &queue_dma;
    slot.data_memory = NULL;

    assert(nus_virtio_blk_wait_complete_next_dma(
        &queue, &pool, &slot, 1u, &queue_dma, &sync_ops, &wait,
        clock_read, yield_once, &wait, 4u, &completed, &status) == 1);
    assert(wait.yields == 4u && wait.ticks == 4u);
    assert(queue.last_used_index == 0u && queue.outstanding == 0u);
    assert(completed == UINT16_MAX && status == 0xA5u);

    wait.ticks = 10u;
    wait.yields = 0u;
    wait.fail_yield = 1;
    assert(nus_virtio_blk_wait_complete_next_dma(
        &queue, &pool, &slot, 1u, &queue_dma, &sync_ops, &wait,
        clock_read, yield_once, &wait, 4u, &completed, &status) == -2);
    assert(wait.yields == 1u);

    assert(nus_virtio_blk_wait_complete_next_dma(
        &queue, &pool, &slot, 1u, &queue_dma, &sync_ops, &wait,
        clock_read, yield_once, &wait, 0u, &completed, &status) == -1);
    puts("[LULUS] Phase 581 bounded VirtIO block completion wait contract");
    return 0;
}
