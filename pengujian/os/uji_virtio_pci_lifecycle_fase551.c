#include "../../src/runtime/os/arch/x86_64/virtio-pci-lifecycle.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_common {
    uint8_t status;
    unsigned reads;
    unsigned writes;
    int reject_driver_ok;
    int fail_write;
} fake_common;

static int fake_read(void *context, uint32_t offset, uint8_t width,
                     uint64_t *value) {
    fake_common *fake = (fake_common *)context;
    if (offset != 20u || width != 1u || value == 0) return -1;
    ++fake->reads;
    *value = fake->status;
    return 0;
}

static int fake_write(void *context, uint32_t offset, uint8_t width,
                      uint64_t value) {
    fake_common *fake = (fake_common *)context;
    if (offset != 20u || width != 1u) return -1;
    ++fake->writes;
    if (fake->fail_write) return -1;
    fake->status = (uint8_t)value;
    if (fake->reject_driver_ok)
        fake->status = (uint8_t)(fake->status &
            (uint8_t)~NUS_VIRTIO_STATUS_DRIVER_OK);
    return 0;
}

static void ready_all(nus_virtio_pci_driver_ready *ready) {
    memset(ready, 1, sizeof(*ready));
    ready->configured_queue_count = 1u;
}

static void reset_fake(fake_common *fake,
                       nus_virtio_pci_common_io *common) {
    memset(fake, 0, sizeof(*fake));
    fake->status = (uint8_t)(NUS_VIRTIO_STATUS_ACKNOWLEDGE |
                             NUS_VIRTIO_STATUS_DRIVER |
                             NUS_VIRTIO_STATUS_FEATURES_OK);
    common->length = NUS_VIRTIO_PCI_COMMON_MIN_LENGTH;
    common->read = fake_read;
    common->write = fake_write;
    common->context = fake;
}

int main(void) {
    fake_common fake;
    nus_virtio_pci_common_io common;
    nus_virtio_pci_driver_ready ready;
    uint8_t verified = UINT8_MAX;

    reset_fake(&fake, &common);
    ready_all(&ready);
    assert(nus_virtio_pci_set_driver_ok(&common, &ready, &verified) == 0);
    assert((verified & NUS_VIRTIO_STATUS_DRIVER_OK) != 0u);
    assert(fake.reads == 2u && fake.writes == 1u);

    /* Each missing prerequisite is rejected before device I/O. */
    {
        uint8_t *fields = (uint8_t *)&ready;
        size_t i;
        for (i = 0u; i < 8u; ++i) {
            reset_fake(&fake, &common);
            ready_all(&ready);
            fields = (uint8_t *)&ready;
            fields[i] = 0u;
            verified = UINT8_MAX;
            assert(nus_virtio_pci_set_driver_ok(
                &common, &ready, &verified) == -3);
            assert(verified == 0u);
            assert(fake.reads == 0u && fake.writes == 0u);
        }
    }

    reset_fake(&fake, &common);
    ready_all(&ready);
    ready.configured_queue_count = 0u;
    assert(nus_virtio_pci_set_driver_ok(&common, &ready, &verified) == -3);
    assert(fake.reads == 0u && fake.writes == 0u);

    reset_fake(&fake, &common);
    ready_all(&ready);
    fake.status = NUS_VIRTIO_STATUS_ACKNOWLEDGE | NUS_VIRTIO_STATUS_DRIVER;
    assert(nus_virtio_pci_set_driver_ok(&common, &ready, &verified) == -5);
    assert(fake.writes == 0u);

    reset_fake(&fake, &common);
    ready_all(&ready);
    fake.status = (uint8_t)(fake.status | NUS_VIRTIO_STATUS_DRIVER_OK);
    assert(nus_virtio_pci_set_driver_ok(&common, &ready, &verified) == -5);
    assert(fake.writes == 0u);

    reset_fake(&fake, &common);
    ready_all(&ready);
    fake.reject_driver_ok = 1;
    assert(nus_virtio_pci_set_driver_ok(&common, &ready, &verified) == -8);
    assert((verified & NUS_VIRTIO_STATUS_DRIVER_OK) == 0u);

    reset_fake(&fake, &common);
    ready_all(&ready);
    fake.fail_write = 1;
    assert(nus_virtio_pci_set_driver_ok(&common, &ready, &verified) == -6);

    puts("Phase 551 VirtIO PCI DRIVER_OK gate: PASS");
    return 0;
}
