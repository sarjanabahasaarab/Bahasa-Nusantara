/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static unsigned int sync_calls;
static int sync_range(void *context, uint64_t physical, uintptr_t virtual_address,
                      uint32_t length, nus_dma_direction direction) {
    (void)context; (void)physical; (void)virtual_address; (void)length; (void)direction;
    ++sync_calls;
    return 0;
}
static int notify_write(void *context, uint32_t offset, uint8_t width, uint64_t value) {
    (void)context; (void)offset; (void)width; (void)value;
    return 0;
}
static int notify_barrier(void *context) { (void)context; return 0; }
static int queue_barrier(void *context) { (void)context; return 0; }

int main(void) {
    _Alignas(16) static uint8_t queue_bytes[256];
    _Alignas(16) static uint8_t wrong_queue_bytes[256];
    _Alignas(16) static uint8_t header_bytes[16];
    _Alignas(16) static uint8_t data_bytes[512];
    static uint8_t status_byte;
    uint16_t owners[8];
    nus_dma_buffer queue_memory = { UINT64_C(0x400000), (uintptr_t)queue_bytes,
                                    sizeof(queue_bytes), NULL };
    nus_dma_buffer wrong_memory = { UINT64_C(0x410000), (uintptr_t)wrong_queue_bytes,
                                    sizeof(wrong_queue_bytes), NULL };
    nus_dma_buffer header_memory = { UINT64_C(0x500000), (uintptr_t)header_bytes,
                                     sizeof(header_bytes), NULL };
    nus_dma_buffer data_memory = { UINT64_C(0x600000), (uintptr_t)data_bytes,
                                   sizeof(data_bytes), NULL };
    nus_dma_buffer status_memory = { UINT64_C(0x700000), (uintptr_t)&status_byte,
                                     1u, NULL };
    nus_virtio_queue_ops queue_ops = { queue_barrier, queue_barrier };
    nus_dma_sync_ops sync_ops = { sync_range, sync_range };
    nus_virtio_notify_io notify = { 2u, 0u, notify_write, notify_barrier, NULL };
    nus_virtio_pci_queue_config config;
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_blk_request request;
    uint32_t used_offset = 148u;

    memset(&queue, 0, sizeof(queue));
    memset(&pool, 0, sizeof(pool));
    memset(&request, 0, sizeof(request));
    memset(&config, 0, sizeof(config));
    assert(nus_virtio_split_queue_init(&queue_memory, 8u, &queue_ops, NULL, &queue) == 0);
    assert(nus_virtio_descriptor_pool_init(&queue, owners, 8u, &pool) == 0);
    assert(nus_virtio_split_queue_matches_memory(&queue, &queue_memory) == 1);
    assert(nus_virtio_split_queue_matches_memory(&queue, &wrong_memory) == 0);

    config.queue_index = 0u;
    config.queue_size = 8u;
    config.descriptor_address = queue_memory.physical_address;
    config.available_address = queue_memory.physical_address + 128u;
    config.used_address = queue_memory.physical_address + used_offset;
    config.notify_offset = 0u;

    /* A different queue allocation must be rejected before any DMA sync. */
    assert(nus_virtio_blk_submit_dma(
        &queue, &pool, &request, &wrong_memory, &header_memory, &data_memory,
        &status_memory, NUS_VIRTIO_BLK_T_IN, 0u, 512u, 128u,
        &sync_ops, NULL, &notify, &config) == -3);
    assert(sync_calls == 0u && queue.outstanding == 0u);

    /* Correct allocation but a forged device ring address must also be rejected. */
    config.available_address += 16u;
    assert(nus_virtio_blk_submit_dma(
        &queue, &pool, &request, &queue_memory, &header_memory, &data_memory,
        &status_memory, NUS_VIRTIO_BLK_T_IN, 0u, 512u, 128u,
        &sync_ops, NULL, &notify, &config) == -3);
    assert(sync_calls == 0u && queue.outstanding == 0u);

    config.available_address -= 16u;
    assert(nus_virtio_blk_submit_dma(
        &queue, &pool, &request, &queue_memory, &header_memory, &data_memory,
        &status_memory, NUS_VIRTIO_BLK_T_IN, 0u, 512u, 128u,
        &sync_ops, NULL, &notify, &config) == 0);
    assert(request.submitted == 1u && queue.outstanding == 1u);
    assert(sync_calls == 4u);

    /* A retry must validate the exact initialized queue allocation too. */
    assert(nus_virtio_blk_notify_pending(
        &queue, &wrong_memory, &sync_ops, NULL, &notify, &config) == -2);
    assert(sync_calls == 4u);
    assert(nus_virtio_blk_notify_pending(
        &queue, &queue_memory, &sync_ops, NULL, &notify, &config) == 0);
    assert(sync_calls == 5u);
    puts("[LULUS] Phase 565 VirtIO queue DMA allocation identity");
    return 0;
}
