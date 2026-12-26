#include "../../src/runtime/os/arch/x86_64/virtio-pci-notify-region.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_mmio {
    unsigned barriers;
    unsigned writes;
    volatile uint8_t *expected_base;
    uint32_t last_offset;
    uint16_t last_value;
    int fail_barrier;
    int fail_write;
} fake_mmio;

static int fake_write16(void *opaque, volatile uint8_t *base,
                        uint32_t offset, uint16_t value) {
    fake_mmio *fake = (fake_mmio *)opaque;
    if (base == NULL || base != fake->expected_base ||
        (offset & 1u) != 0u)
        return -1;
    fake->writes++;
    fake->last_offset = offset;
    fake->last_value = value;
    return fake->fail_write ? -1 : 0;
}

static int fake_barrier(void *opaque) {
    fake_mmio *fake = (fake_mmio *)opaque;
    fake->barriers++;
    return fake->fail_barrier ? -1 : 0;
}

int main(void) {
    volatile uint8_t mmio_bytes[32];
    nus_virtio_pci_capability capability;
    nus_virtio_mmio_region region;
    nus_virtio_pci_notify_platform platform;
    nus_virtio_pci_queue_config queue;
    fake_mmio fake;

    memset(&capability, 0, sizeof(capability));
    memset(&region, 0, sizeof(region));
    memset(&platform, 0, sizeof(platform));
    memset(&queue, 0, sizeof(queue));
    memset(&fake, 0, sizeof(fake));

    capability.cfg_type = NUS_VIRTIO_PCI_CAP_NOTIFY;
    capability.length = sizeof(mmio_bytes);
    capability.notify_multiplier = 2u;
    capability.has_notify_multiplier = 1u;

    region.length = sizeof(mmio_bytes);
    region.virtual_address = mmio_bytes;
    fake.expected_base = mmio_bytes;

    platform.write16 = fake_write16;
    platform.write_barrier = fake_barrier;
    platform.context = &fake;

    queue.queue_index = 3u;
    queue.queue_size = 8u;
    queue.notify_offset = 4u;

    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == 0);
    assert(fake.barriers == 1u && fake.writes == 1u);
    assert(fake.last_offset == 8u && fake.last_value == 3u);

    fake.barriers = fake.writes = 0u;
    capability.cfg_type = NUS_VIRTIO_PCI_CAP_COMMON;
    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == -2);
    assert(fake.writes == 0u);

    capability.cfg_type = NUS_VIRTIO_PCI_CAP_NOTIFY;
    capability.has_notify_multiplier = 0u;
    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == -2);
    capability.has_notify_multiplier = 1u;

    region.length--;
    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == -3);
    region.length++;

    fake.fail_barrier = 1;
    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == -6);
    assert(fake.writes == 0u);
    fake.fail_barrier = 0;

    fake.fail_write = 1;
    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == -7);
    fake.fail_write = 0;

    capability.notify_multiplier = UINT32_MAX;
    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == -4);
    capability.notify_multiplier = 2u;

    platform.write16 = NULL;
    assert(nus_virtio_pci_notify_mapped_queue(
               &capability, &region, &platform, &queue) == -4);

    /* Long-lived block-device callbacks must not retain a stack context or
       depend on the temporary platform descriptor object. */
    {
        nus_virtio_pci_notify_binding binding;
        nus_virtio_notify_io persistent;
        platform.write16 = fake_write16;
        platform.write_barrier = fake_barrier;
        assert(nus_virtio_pci_notify_bind_mapped_region(
            &capability, &region, &platform, &binding, &persistent) == 0);
        platform.write16 = NULL;
        platform.write_barrier = NULL;
        fake.writes = 0u;
        fake.barriers = 0u;
        assert(persistent.write(persistent.context, 8u, 2u, 5u) == 0);
        assert(persistent.write_barrier(persistent.context) == 0);
        assert(fake.writes == 1u && fake.barriers == 1u);
        assert(fake.last_offset == 8u && fake.last_value == 5u);
    }

    puts("Phase 538 VirtIO PCI mapped notify tests: PASS");
    return 0;
}
