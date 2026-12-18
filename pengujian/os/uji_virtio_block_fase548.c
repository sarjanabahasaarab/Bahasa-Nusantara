/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_platform {
    unsigned int sync_device;
    unsigned int sync_cpu;
    unsigned int notify_writes;
    unsigned int notify_barriers;
    uint32_t last_notify_offset;
    uint16_t last_notify_value;
    int fail_sync_device;
    int fail_notify;
} fake_platform;

static int sync_device(void *opaque, uint64_t physical, uintptr_t virtual_address,
                       uint32_t length, nus_dma_direction direction) {
    fake_platform *p = (fake_platform *)opaque;
    assert(physical != 0u && virtual_address != 0u && length != 0u);
    assert(direction == NUS_DMA_TO_DEVICE ||
           direction == NUS_DMA_FROM_DEVICE ||
           direction == NUS_DMA_BIDIRECTIONAL);
    p->sync_device++;
    return p->fail_sync_device;
}

static int sync_cpu(void *opaque, uint64_t physical, uintptr_t virtual_address,
                    uint32_t length, nus_dma_direction direction) {
    fake_platform *p = (fake_platform *)opaque;
    assert(physical != 0u && virtual_address != 0u && length != 0u);
    assert(direction == NUS_DMA_FROM_DEVICE ||
           direction == NUS_DMA_BIDIRECTIONAL);
    p->sync_cpu++;
    return 0;
}

static int write_notify(void *opaque, uint32_t offset,
                        uint8_t width, uint64_t value) {
    fake_platform *p = (fake_platform *)opaque;
    assert(width == 2u && value <= UINT16_MAX);
    p->notify_writes++;
    p->last_notify_offset = offset;
    p->last_notify_value = (uint16_t)value;
    return p->fail_notify;
}

static int notify_barrier(void *opaque) {
    fake_platform *p = (fake_platform *)opaque;
    p->notify_barriers++;
    return 0;
}

static int queue_write_barrier(void *opaque) {
    (void)opaque;
    return 0;
}

static int queue_read_barrier(void *opaque) {
    (void)opaque;
    return 0;
}

int main(void) {
    _Alignas(16) static uint8_t queue_bytes[256];
    _Alignas(16) static uint8_t header_bytes[16];
    _Alignas(16) static uint8_t data_bytes[512];
    _Alignas(16) static uint8_t status_bytes[1];
    nus_dma_buffer queue_dma = { UINT64_C(0x400000), (uintptr_t)queue_bytes,
                                 sizeof(queue_bytes), NULL };
    nus_dma_buffer header_dma = { UINT64_C(0x410000), (uintptr_t)header_bytes,
                                  sizeof(header_bytes), NULL };
    nus_dma_buffer data_dma = { UINT64_C(0x420000), (uintptr_t)data_bytes,
                                sizeof(data_bytes), NULL };
    nus_dma_buffer status_dma = { UINT64_C(0x430000), (uintptr_t)status_bytes,
                                  sizeof(status_bytes), NULL };
    nus_virtio_queue_ops qops = { queue_write_barrier, queue_read_barrier };
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_blk_request request;
    nus_virtio_queue_completion completion;
    nus_dma_sync_ops sync_ops = { sync_device, sync_cpu };
    nus_virtio_notify_io notify;
    nus_virtio_pci_queue_config queue_config;
    fake_platform platform;
    uint16_t owners[8];
    uint8_t result_status = 0xFFu;

    memset(&platform, 0, sizeof(platform));
    memset(&queue, 0, sizeof(queue));
    memset(&pool, 0, sizeof(pool));
    memset(&request, 0, sizeof(request));
    assert(nus_virtio_split_queue_init(&queue_dma, 8u, &qops, NULL, &queue) == 0);
    assert(nus_virtio_descriptor_pool_init(&queue, owners, 8u, &pool) == 0);

    notify.length = 64u;
    notify.offset_multiplier = 4u;
    notify.write = write_notify;
    notify.write_barrier = notify_barrier;
    notify.context = &platform;
    queue_config.queue_index = 1u;
    queue_config.queue_size = 8u;
    queue_config.descriptor_address = queue_dma.physical_address;
    queue_config.available_address = queue_dma.physical_address + 128u;
    queue_config.used_address = queue_dma.physical_address + 148u;
    queue_config.notify_offset = 2u;

    assert(nus_virtio_blk_submit_dma(
        &queue, &pool, &request, &queue_dma, &header_dma, &data_dma,
        &status_dma, NUS_VIRTIO_BLK_T_IN, 0u, 512u, 1024u,
        &sync_ops, &platform, &notify, &queue_config) == 0);
    assert(request.submitted == 1u);
    assert(platform.sync_device == 4u);
    assert(platform.notify_barriers == 1u);
    assert(platform.notify_writes == 1u);
    assert(platform.last_notify_offset == 8u);
    assert(platform.last_notify_value == 1u);
    assert(header_bytes[0] == NUS_VIRTIO_BLK_T_IN);
    assert(status_bytes[0] == NUS_VIRTIO_BLK_STATUS_PENDING);

    status_bytes[0] = NUS_VIRTIO_BLK_S_OK;
    queue.used_ring[0].id = request.descriptor_head;
    queue.used_ring[0].length = 513u;
    *queue.used_index = 1u;
    assert(nus_virtio_blk_complete_dma(
        &queue, &pool, &request, &queue_dma, &status_dma,
        &sync_ops, &platform, &result_status) == 0);
    assert(result_status == NUS_VIRTIO_BLK_S_OK);
    assert(request.submitted == 0u);
    assert(platform.sync_cpu == 2u);

    /* A failed doorbell leaves ownership published; the explicit retry
       re-synchronizes the queue before attempting the notification again. */
    platform.fail_notify = 1;
    assert(nus_virtio_blk_submit_dma(
        &queue, &pool, &request, &queue_dma, &header_dma, &data_dma,
        &status_dma, NUS_VIRTIO_BLK_T_OUT, 1u, 512u, 1024u,
        &sync_ops, &platform, &notify, &queue_config) == -11);
    assert(request.submitted == 1u);
    platform.fail_notify = 0;
    assert(nus_virtio_blk_notify_pending(
        &queue, &queue_dma, &sync_ops, &platform, &notify, &queue_config) == 0);
    assert(platform.notify_writes == 3u);
    puts("[LULUS] Phase 548 DMA synchronization and PCI notification contract");
    return 0;
}
