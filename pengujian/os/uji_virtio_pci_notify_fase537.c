#include "../../src/runtime/os/arch/x86_64/virtio-pci-notify.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_device {
    uint8_t memory[64];
    unsigned barriers;
    unsigned writes;
    int fail_barrier;
    int fail_write;
    uint32_t last_offset;
    uint8_t last_width;
    uint64_t last_value;
} fake_device;

static int fake_barrier(void *context) {
    fake_device *device = (fake_device *)context;
    device->barriers++;
    return device->fail_barrier ? -1 : 0;
}

static int fake_write(void *context, uint32_t offset, uint8_t width,
                      uint64_t value) {
    fake_device *device = (fake_device *)context;
    if (width != 2u || (offset & 1u) != 0u ||
        offset > sizeof(device->memory) ||
        width > sizeof(device->memory) - offset)
        return -1;
    device->writes++;
    device->last_offset = offset;
    device->last_width = width;
    device->last_value = value;
    device->memory[offset] = (uint8_t)value;
    device->memory[offset + 1u] = (uint8_t)(value >> 8);
    return device->fail_write ? -1 : 0;
}

static nus_virtio_notify_io make_notify(fake_device *device,
                                        uint32_t length,
                                        uint32_t multiplier) {
    nus_virtio_notify_io io;
    memset(&io, 0, sizeof(io));
    io.length = length;
    io.offset_multiplier = multiplier;
    io.write = fake_write;
    io.write_barrier = fake_barrier;
    io.context = device;
    return io;
}

int main(void) {
    fake_device device;
    nus_virtio_pci_queue_config queue;
    nus_virtio_notify_io notify;

    memset(&device, 0, sizeof(device));
    memset(&queue, 0, sizeof(queue));
    queue.queue_index = 3u;
    queue.queue_size = 8u;
    queue.notify_offset = 4u;
    notify = make_notify(&device, 32u, 2u);
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == 0);
    assert(device.barriers == 1u && device.writes == 1u);
    assert(device.last_offset == 8u && device.last_width == 2u);
    assert(device.last_value == 3u);

    /* A zero multiplier is valid: all queues share the same doorbell. */
    memset(&device, 0, sizeof(device));
    notify = make_notify(&device, 2u, 0u);
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == 0);
    assert(device.last_offset == 0u);

    /* Bounds, alignment, overflow and callback failures must not write. */
    memset(&device, 0, sizeof(device));
    notify = make_notify(&device, 9u, 2u);
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == -5);
    assert(device.writes == 0u);

    notify = make_notify(&device, 32u, UINT32_MAX);
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == -4);
    assert(device.writes == 0u);

    queue.notify_offset = 3u;
    notify = make_notify(&device, 32u, 1u);
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == -5);
    assert(device.writes == 0u);
    queue.notify_offset = 4u;

    notify = make_notify(&device, 32u, 2u);
    device.fail_barrier = 1;
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == -6);
    assert(device.writes == 0u);

    device.fail_barrier = 0;
    device.fail_write = 1;
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == -7);
    assert(device.writes == 1u);

    notify.write = 0;
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == -2);
    notify = make_notify(&device, 32u, 2u);
    queue.queue_size = 0u;
    assert(nus_virtio_pci_notify_queue(&notify, &queue) == -3);
    queue.queue_size = 8u;
    assert(nus_virtio_pci_notify_queue(0, &queue) == -1);

    puts("Phase 537 VirtIO PCI notify tests: PASS");
    return 0;
}
