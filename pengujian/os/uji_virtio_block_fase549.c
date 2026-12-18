/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_dma { unsigned int device_syncs; unsigned int cpu_syncs; } fake_dma;

static int sync_device(void *ctx, uint64_t p, uintptr_t v, uint32_t n,
                       nus_dma_direction d) {
    fake_dma *f = (fake_dma *)ctx;
    (void)d; assert(p != 0u && v != 0u && n != 0u); ++f->device_syncs; return 0;
}
static int sync_cpu(void *ctx, uint64_t p, uintptr_t v, uint32_t n,
                    nus_dma_direction d) {
    fake_dma *f = (fake_dma *)ctx;
    (void)d; assert(p != 0u && v != 0u && n != 0u); ++f->cpu_syncs; return 0;
}
static int barrier(void *ctx) { (void)ctx; return 0; }
static int notify_write(void *ctx, uint32_t o, uint8_t w, uint64_t v) {
    (void)ctx; (void)o; (void)w; (void)v; return 0;
}

int main(void) {
    _Alignas(16) static uint8_t qbytes[256], h1[16], h2[16];
    _Alignas(16) static uint8_t d1[512], d2[512], s1[1], s2[1];
    nus_dma_buffer qdma = { UINT64_C(0x500000), (uintptr_t)qbytes, sizeof(qbytes), NULL };
    nus_dma_buffer hdma1 = { UINT64_C(0x510000), (uintptr_t)h1, sizeof(h1), NULL };
    nus_dma_buffer hdma2 = { UINT64_C(0x520000), (uintptr_t)h2, sizeof(h2), NULL };
    nus_dma_buffer ddma1 = { UINT64_C(0x530000), (uintptr_t)d1, sizeof(d1), NULL };
    nus_dma_buffer ddma2 = { UINT64_C(0x540000), (uintptr_t)d2, sizeof(d2), NULL };
    nus_dma_buffer sdma1 = { UINT64_C(0x550000), (uintptr_t)s1, sizeof(s1), NULL };
    nus_dma_buffer sdma2 = { UINT64_C(0x560000), (uintptr_t)s2, sizeof(s2), NULL };
    nus_virtio_queue_ops qops = { barrier, barrier };
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_blk_request r1, r2;
    nus_virtio_blk_completion_slot slots[2];
    nus_dma_sync_ops sync = { sync_device, sync_cpu };
    nus_virtio_notify_io notify = { 64u, 4u, notify_write, barrier, NULL };
    nus_virtio_pci_queue_config cfg = {
        0u, 8u, UINT64_C(0x500000), UINT64_C(0x500084),
        UINT64_C(0x500098), 0u
    };
    fake_dma fake = { 0u, 0u };
    uint16_t owners[8], completed = UINT16_MAX;
    uint8_t status = 0xFFu;

    memset(&queue, 0, sizeof(queue));
    memset(&pool, 0, sizeof(pool));
    memset(&r1, 0, sizeof(r1));
    memset(&r2, 0, sizeof(r2));
    assert(nus_virtio_split_queue_init(&qdma, 8u, &qops, NULL, &queue) == 0);
    assert(nus_virtio_descriptor_pool_init(&queue, owners, 8u, &pool) == 0);

    assert(nus_virtio_blk_submit_dma(&queue, &pool, &r1, &qdma, &hdma1,
        &ddma1, &sdma1, NUS_VIRTIO_BLK_T_IN, 0u, 512u, 32u,
        &sync, &fake, &notify, &cfg) == 0);
    assert(nus_virtio_blk_submit_dma(&queue, &pool, &r2, &qdma, &hdma2,
        &ddma2, &sdma2, NUS_VIRTIO_BLK_T_IN, 1u, 512u, 32u,
        &sync, &fake, &notify, &cfg) == 0);
    assert(queue.outstanding == 2u);

    /* Device completes the second request first: dispatch must match by ID. */
    s2[0] = NUS_VIRTIO_BLK_S_OK;
    s1[0] = NUS_VIRTIO_BLK_S_IOERR;
    queue.used_ring[0].id = r2.descriptor_head;
    queue.used_ring[0].length = 513u;
    queue.used_ring[1].id = r1.descriptor_head;
    queue.used_ring[1].length = 513u;
    *queue.used_index = 2u;
    slots[0].request = &r1; slots[0].status_memory = &sdma1; slots[0].data_memory = &ddma1;
    slots[1].request = &r2; slots[1].status_memory = &sdma2; slots[1].data_memory = &ddma2;

    assert(nus_virtio_blk_complete_next_dma(&queue, &pool, slots, 2u,
        &qdma, &sync, &fake, &completed, &status) == 0);
    assert(completed == 1u && status == NUS_VIRTIO_BLK_S_OK);
    assert(r2.submitted == 0u && r1.submitted == 1u);
    assert(queue.outstanding == 1u);

    assert(nus_virtio_blk_complete_next_dma(&queue, &pool, slots, 2u,
        &qdma, &sync, &fake, &completed, &status) == 0);
    assert(completed == 0u && status == NUS_VIRTIO_BLK_S_IOERR);
    assert(r1.submitted == 0u && queue.outstanding == 0u);
    assert(nus_virtio_blk_complete_next_dma(&queue, &pool, slots, 2u,
        &qdma, &sync, &fake, &completed, &status) == 1);
    assert(fake.cpu_syncs == 7u);
    puts("[LULUS] Phase 549 VirtIO Block out-of-order completion dispatch");
    return 0;
}
