#include "virtio-block-device.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_platform {
    nus_virtio_blk_block_device *adapter;
    nus_virtio_split_queue *queue;
    uint64_t ticks;
    uint32_t notifications;
    uint32_t yields;
    uint32_t feature_select;
    uint8_t device_status;
    uint8_t complete_next;
    uint8_t fail_first_notification;
    uint8_t write_payload_seen;
} fake_platform;

static int sync_range(void *opaque, uint64_t physical, uintptr_t virtual_address,
                      uint32_t length, nus_dma_direction direction) {
    (void)opaque;
    assert(physical != 0u && virtual_address != (uintptr_t)0u && length != 0u);
    assert(direction == NUS_DMA_TO_DEVICE ||
           direction == NUS_DMA_FROM_DEVICE ||
           direction == NUS_DMA_BIDIRECTIONAL);
    return 0;
}

static int queue_barrier(void *opaque) {
    (void)opaque;
    return 0;
}

static int notify_write(void *opaque, uint32_t offset,
                         uint8_t width, uint64_t value) {
    fake_platform *fake = (fake_platform *)opaque;
    assert(offset == 8u && width == 2u && value == 0u);
    ++fake->notifications;
    if (fake->fail_first_notification != 0u) {
        fake->fail_first_notification = 0u;
        return -1;
    }
    return 0;
}

static int notify_barrier(void *opaque) {
    (void)opaque;
    return 0;
}

static int common_read(void *opaque, uint32_t offset,
                       uint8_t width, uint64_t *value) {
    fake_platform *fake = (fake_platform *)opaque;
    if (value == NULL) return -1;
    if (offset == 20u && width == 1u) {
        *value = fake->device_status;
        return 0;
    }
    if (offset == 12u && width == 4u) {
        *value = fake->feature_select == 0u
            ? (UINT32_C(1) << NUS_VIRTIO_BLK_F_FLUSH) : 0u;
        return 0;
    }
    return -1;
}

static int common_write(void *opaque, uint32_t offset,
                        uint8_t width, uint64_t value) {
    fake_platform *fake = (fake_platform *)opaque;
    if (offset == 8u && width == 4u && value <= 1u) {
        fake->feature_select = (uint32_t)value;
        return 0;
    }
    if (offset == 20u && width == 1u && value <= UINT8_MAX) {
        fake->device_status = (uint8_t)value;
        return 0;
    }
    return -1;
}

static uint64_t read_clock(void *opaque) {
    fake_platform *fake = (fake_platform *)opaque;
    return fake->ticks;
}

static int yield_device(void *opaque) {
    fake_platform *fake = (fake_platform *)opaque;
    nus_virtio_blk_block_device *adapter = fake->adapter;
    ++fake->yields;
    ++fake->ticks;
    if (fake->complete_next == 0u) return 0;

    if (adapter->request.operation == NUS_VIRTIO_BLK_T_IN) {
        memset((void *)adapter->data_memory.virtual_address, 0xA7,
               adapter->request.data_length);
    } else if (adapter->request.operation == NUS_VIRTIO_BLK_T_OUT) {
        const uint8_t *data =
            (const uint8_t *)adapter->data_memory.virtual_address;
        fake->write_payload_seen = data[0] == 0x5Bu &&
            data[adapter->request.data_length - 1u] == 0x5Bu;
    }
    *(uint8_t *)adapter->status_memory.virtual_address = NUS_VIRTIO_BLK_S_OK;
    {
        uint16_t ring_slot = (uint16_t)(
            adapter->queue->last_used_index % adapter->queue->queue_size);
        adapter->queue->used_ring[ring_slot].id =
            adapter->request.descriptor_head;
        adapter->queue->used_ring[ring_slot].length =
            adapter->request.operation == NUS_VIRTIO_BLK_T_IN
                ? adapter->request.data_length + 1u : 1u;
        *adapter->queue->used_index =
            (uint16_t)(adapter->queue->last_used_index + 1u);
    }
    fake->complete_next = 0u;
    return 0;
}

int main(void) {
    _Alignas(16) static uint8_t queue_bytes[256];
    _Alignas(16) static uint8_t header_bytes[16];
    _Alignas(16) static uint8_t data_bytes[4096];
    _Alignas(16) static uint8_t status_bytes[1];
    nus_dma_buffer queue_dma = {
        UINT64_C(0x400000), (uintptr_t)queue_bytes, sizeof(queue_bytes), NULL
    };
    nus_dma_buffer header_dma = {
        UINT64_C(0x410000), (uintptr_t)header_bytes, sizeof(header_bytes), NULL
    };
    nus_dma_buffer data_dma = {
        UINT64_C(0x420000), (uintptr_t)data_bytes, sizeof(data_bytes), NULL
    };
    nus_dma_buffer status_dma = {
        UINT64_C(0x430000), (uintptr_t)status_bytes, sizeof(status_bytes), NULL
    };
    nus_virtio_queue_ops queue_ops = {queue_barrier, queue_barrier};
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_blk_block_device adapter;
    nus_block_device device;
    nus_virtio_pci_common_io common;
    nus_dma_sync_ops sync_ops = {sync_range, sync_range};
    nus_virtio_notify_io notify;
    nus_virtio_pci_queue_config queue_config;
    fake_platform fake;
    uint16_t owners[8];
    uint8_t read_buffer[1024];
    uint8_t write_buffer[1024];

    memset(&fake, 0, sizeof(fake));
    fake.device_status = 0x0Fu; /* ACKNOWLEDGE | DRIVER | FEATURES_OK | DRIVER_OK */
    assert(nus_virtio_split_queue_init(
        &queue_dma, 8u, &queue_ops, &fake, &queue) == 0);
    assert(nus_virtio_descriptor_pool_init(&queue, owners, 8u, &pool) == 0);

    common = (nus_virtio_pci_common_io){
        56u, common_read, common_write, &fake
    };
    notify = (nus_virtio_notify_io){
        64u, 4u, notify_write, notify_barrier, &fake
    };
    queue_config = (nus_virtio_pci_queue_config){
        0u, 8u, queue_dma.physical_address,
        queue_dma.physical_address + 128u,
        queue_dma.physical_address + 148u, 2u
    };

    assert(nus_virtio_blk_block_device_init(
        &adapter, &device, &queue, &pool,
        &queue_dma, &header_dma, &data_dma, &status_dma,
        &common, &sync_ops, &fake, &notify, &queue_config,
        read_clock, yield_device, &fake, 128u, 100u) == 0);
    fake.adapter = &adapter;
    fake.queue = &queue;
    assert(device.block_size == 512u && device.total_blocks == 128u);
    assert(adapter.state == NUS_VIRTIO_BLK_DEVICE_READY);

    /* READ uses the DMA bounce buffer and copies only after validated completion. */
    memset(read_buffer, 0, sizeof(read_buffer));
    fake.complete_next = 1u;
    assert(nus_block_device_read(&device, 4u, 2u,
        read_buffer, sizeof(read_buffer)) == NUS_BLOCK_IO_OK);
    for (size_t i = 0u; i < sizeof(read_buffer); ++i)
        assert(read_buffer[i] == 0xA7u);
    assert(adapter.state == NUS_VIRTIO_BLK_DEVICE_READY);

    /* WRITE copies caller bytes to DMA memory before queue publication. */
    memset(write_buffer, 0x5B, sizeof(write_buffer));
    fake.complete_next = 1u;
    fake.fail_first_notification = 1u;
    assert(nus_block_device_write(&device, 8u, 2u,
        write_buffer, sizeof(write_buffer)) == NUS_BLOCK_IO_OK);
    assert(fake.write_payload_seen == 1u);
    assert(fake.notifications == 3u); /* READ + failed doorbell + retry. */

    /* Durable filesystem flush is forwarded as a negotiated VirtIO FLUSH request. */
    fake.complete_next = 1u;
    assert(nus_virtio_blk_block_device_flush(&adapter) == 0);
    assert(adapter.state == NUS_VIRTIO_BLK_DEVICE_READY);

    /* Generic range validation rejects out-of-capacity I/O before DMA submit. */
    assert(nus_block_device_read(&device, 128u, 1u,
        read_buffer, 512u) == NUS_BLOCK_IO_RANGE);
    assert(adapter.state == NUS_VIRTIO_BLK_DEVICE_READY);

    /* Caller buffers may not alias DMA-owned storage or adapter state. */
    assert(nus_block_device_read(&device, 0u, 1u,
        data_bytes, 512u) == NUS_BLOCK_IO_FAILED);
    assert(nus_block_device_write(&device, 0u, 1u,
        data_bytes, 512u) == NUS_BLOCK_IO_FAILED);
    assert(adapter.state == NUS_VIRTIO_BLK_DEVICE_READY);

    /* Timeout fails closed: descriptors and DMA remain owned, never reused. */
    adapter.timeout_ticks = 2u;
    fake.complete_next = 0u;
    assert(nus_block_device_read(&device, 0u, 1u,
        read_buffer, 512u) == NUS_BLOCK_IO_FAILED);
    assert(nus_virtio_blk_block_device_is_faulted(&adapter) == 1);
    assert(queue.outstanding == 1u);
    assert(nus_block_device_read(&device, 0u, 1u,
        read_buffer, 512u) == NUS_BLOCK_IO_FAILED);

    puts("[LULUS] VirtIO Block generic adapter: READ/WRITE/FLUSH, doorbell retry, bounds and timeout fail-closed.");
    return 0;
}
