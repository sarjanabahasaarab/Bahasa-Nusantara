#include "virtio-pci-features.h"

#include <stdint.h>

#define VIRTIO_COMMON_DEVICE_FEATURE_SELECT 0u
#define VIRTIO_COMMON_DEVICE_FEATURE        4u
#define VIRTIO_COMMON_DRIVER_FEATURE_SELECT 8u
#define VIRTIO_COMMON_DRIVER_FEATURE        12u
#define VIRTIO_COMMON_DEVICE_STATUS         20u

static int read32(const nus_virtio_pci_common_io *common,
                  uint32_t offset, uint32_t *value) {
    uint64_t raw = 0u;
    if (value == NULL || common == NULL || common->read == NULL ||
        offset > common->length || 4u > common->length - offset ||
        (offset & 3u) != 0u) return -1;
    if (common->read(common->context, offset, 4u, &raw) != 0 ||
        raw > UINT32_MAX) return -2;
    *value = (uint32_t)raw;
    return 0;
}

static int write32(const nus_virtio_pci_common_io *common,
                   uint32_t offset, uint32_t value) {
    if (common == NULL || common->write == NULL ||
        offset > common->length || 4u > common->length - offset ||
        (offset & 3u) != 0u) return -1;
    return common->write(common->context, offset, 4u, value) == 0 ? 0 : -2;
}

static int read8(const nus_virtio_pci_common_io *common,
                 uint32_t offset, uint8_t *value) {
    uint64_t raw = 0u;
    if (value == NULL || common == NULL || common->read == NULL ||
        offset >= common->length) return -1;
    if (common->read(common->context, offset, 1u, &raw) != 0 ||
        raw > UINT8_MAX) return -2;
    *value = (uint8_t)raw;
    return 0;
}

static int write8(const nus_virtio_pci_common_io *common,
                  uint32_t offset, uint8_t value) {
    if (common == NULL || common->write == NULL ||
        offset >= common->length) return -1;
    return common->write(common->context, offset, 1u, value) == 0 ? 0 : -2;
}

static int read_device_features(const nus_virtio_pci_common_io *common,
                                uint64_t *features) {
    uint32_t low = 0u, high = 0u;
    if (write32(common, VIRTIO_COMMON_DEVICE_FEATURE_SELECT, 0u) != 0 ||
        read32(common, VIRTIO_COMMON_DEVICE_FEATURE, &low) != 0 ||
        write32(common, VIRTIO_COMMON_DEVICE_FEATURE_SELECT, 1u) != 0 ||
        read32(common, VIRTIO_COMMON_DEVICE_FEATURE, &high) != 0)
        return -1;
    *features = ((uint64_t)high << 32) | (uint64_t)low;
    return 0;
}

int nus_virtio_pci_negotiate_features(
    const nus_virtio_pci_common_io *common,
    uint64_t driver_features,
    uint64_t required_features,
    uint64_t *accepted_features) {
    uint64_t device_features = 0u;
    uint8_t status = 0u;
    uint8_t verified_status = 0u;

    if (accepted_features == NULL) return -1;
    *accepted_features = 0u;
    if (common == NULL || common->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH ||
        common->read == NULL || common->write == NULL) return -2;
    if ((required_features & ~driver_features) != 0u) return -3;

    if (read8(common, VIRTIO_COMMON_DEVICE_STATUS, &status) != 0)
        return -4;
    if ((status & (NUS_VIRTIO_STATUS_ACKNOWLEDGE |
                   NUS_VIRTIO_STATUS_DRIVER)) !=
                  (NUS_VIRTIO_STATUS_ACKNOWLEDGE |
                   NUS_VIRTIO_STATUS_DRIVER) ||
        (status & (NUS_VIRTIO_STATUS_FAILED |
                   NUS_VIRTIO_STATUS_FEATURES_OK |
                   NUS_VIRTIO_STATUS_DRIVER_OK)) != 0u)
        return -5;

    if (read_device_features(common, &device_features) != 0) return -6;
    if ((driver_features & ~device_features) != 0u) return -7;
    if ((required_features & ~device_features) != 0u) return -8;

    if (write32(common, VIRTIO_COMMON_DRIVER_FEATURE_SELECT, 0u) != 0 ||
        write32(common, VIRTIO_COMMON_DRIVER_FEATURE,
                (uint32_t)driver_features) != 0 ||
        write32(common, VIRTIO_COMMON_DRIVER_FEATURE_SELECT, 1u) != 0 ||
        write32(common, VIRTIO_COMMON_DRIVER_FEATURE,
                (uint32_t)(driver_features >> 32)) != 0)
        return -9;

    if (write8(common, VIRTIO_COMMON_DEVICE_STATUS,
               (uint8_t)(status | NUS_VIRTIO_STATUS_FEATURES_OK)) != 0)
        return -10;
    if (read8(common, VIRTIO_COMMON_DEVICE_STATUS, &verified_status) != 0)
        return -11;
    if ((verified_status & NUS_VIRTIO_STATUS_FEATURES_OK) == 0u) {
        (void)write8(common, VIRTIO_COMMON_DEVICE_STATUS,
                     (uint8_t)(verified_status | NUS_VIRTIO_STATUS_FAILED));
        return -12;
    }

    *accepted_features = driver_features;
    return 0;
}
