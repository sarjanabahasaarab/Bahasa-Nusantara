#include "../../src/runtime/os/arch/x86_64/virtio-pci-features.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_common {
    uint32_t device_select;
    uint32_t driver_select;
    uint32_t device_features[2];
    uint32_t driver_features[2];
    uint8_t status;
    unsigned reads;
    unsigned writes;
    int reject_features_ok;
} fake_common;

static int fake_read(void *context, uint32_t offset, uint8_t width,
                    uint64_t *value) {
    fake_common *fake = (fake_common *)context;
    assert(value != NULL);
    ++fake->reads;
    if (width == 1u && offset == 20u) {
        *value = fake->reject_features_ok
            ? (uint8_t)(fake->status & (uint8_t)~NUS_VIRTIO_STATUS_FEATURES_OK)
            : fake->status;
        return 0;
    }
    if (width == 4u && offset == 4u) {
        *value = fake->device_features[fake->device_select & 1u];
        return 0;
    }
    return -1;
}

static int fake_write(void *context, uint32_t offset, uint8_t width,
                     uint64_t value) {
    fake_common *fake = (fake_common *)context;
    ++fake->writes;
    if (width == 4u && offset == 0u) {
        fake->device_select = (uint32_t)value;
        return 0;
    }
    if (width == 4u && offset == 8u) {
        fake->driver_select = (uint32_t)value;
        return 0;
    }
    if (width == 4u && offset == 12u) {
        fake->driver_features[fake->driver_select & 1u] = (uint32_t)value;
        return 0;
    }
    if (width == 1u && offset == 20u) {
        fake->status = (uint8_t)value;
        return 0;
    }
    return -1;
}

int main(void) {
    fake_common fake;
    nus_virtio_pci_common_io common;
    uint64_t accepted = UINT64_MAX;
    const uint64_t supported = UINT64_C(0x0000000200000005);

    memset(&fake, 0, sizeof(fake));
    fake.device_features[0] = 0x00000005u;
    fake.device_features[1] = 0x00000002u;
    fake.status = NUS_VIRTIO_STATUS_ACKNOWLEDGE | NUS_VIRTIO_STATUS_DRIVER;
    common.length = NUS_VIRTIO_PCI_COMMON_MIN_LENGTH;
    common.read = fake_read;
    common.write = fake_write;
    common.context = &fake;

    assert(nus_virtio_pci_negotiate_features(
        &common, supported, UINT64_C(0x0000000200000001), &accepted) == 0);
    assert(accepted == supported);
    assert(fake.driver_features[0] == 0x00000005u);
    assert(fake.driver_features[1] == 0x00000002u);
    assert((fake.status & NUS_VIRTIO_STATUS_FEATURES_OK) != 0u);

    /* Missing required driver feature is rejected before any device access. */
    {
        unsigned reads_before = fake.reads, writes_before = fake.writes;
        accepted = UINT64_MAX;
        assert(nus_virtio_pci_negotiate_features(
            &common, supported, UINT64_C(0x8), &accepted) == -3);
        assert(accepted == 0u);
        assert(fake.reads == reads_before && fake.writes == writes_before);
    }

    /* A device that clears FEATURES_OK rejects negotiation. */
    memset(&fake, 0, sizeof(fake));
    fake.device_features[0] = 0x00000005u;
    fake.device_features[1] = 0x00000002u;
    fake.status = NUS_VIRTIO_STATUS_ACKNOWLEDGE | NUS_VIRTIO_STATUS_DRIVER;
    fake.reject_features_ok = 1;
    accepted = UINT64_MAX;
    assert(nus_virtio_pci_negotiate_features(
        &common, supported, 0u, &accepted) == -12);
    assert(accepted == 0u);

    /* Missing ACKNOWLEDGE/DRIVER state must not program feature registers. */
    memset(&fake, 0, sizeof(fake));
    accepted = UINT64_MAX;
    assert(nus_virtio_pci_negotiate_features(
        &common, supported, 0u, &accepted) == -5);
    assert(accepted == 0u && fake.writes == 0u);

    puts("Phase 544 VirtIO PCI feature negotiation: PASS");
    return 0;
}
