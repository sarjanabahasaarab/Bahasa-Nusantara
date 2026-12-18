#include "virtio-pci-lifecycle.h"

#include <stdint.h>

#define VIRTIO_COMMON_DEVICE_STATUS 20u

static int read_status(const nus_virtio_pci_common_io *common,
                       uint8_t *status) {
    uint64_t raw = 0u;
    if (common == 0 || status == 0 || common->read == 0 ||
        common->length <= VIRTIO_COMMON_DEVICE_STATUS) return -1;
    if (common->read(common->context, VIRTIO_COMMON_DEVICE_STATUS,
                     1u, &raw) != 0 || raw > UINT8_MAX) return -2;
    *status = (uint8_t)raw;
    return 0;
}

static int write_status(const nus_virtio_pci_common_io *common,
                        uint8_t status) {
    if (common == 0 || common->write == 0 ||
        common->length <= VIRTIO_COMMON_DEVICE_STATUS) return -1;
    return common->write(common->context, VIRTIO_COMMON_DEVICE_STATUS,
                         1u, status) == 0 ? 0 : -2;
}

static int all_ready(const nus_virtio_pci_driver_ready *ready) {
    return ready != 0 &&
        ready->device_identified == 1u &&
        ready->common_config_mapped == 1u &&
        ready->features_negotiated == 1u &&
        ready->dma_buffers_ready == 1u &&
        ready->queues_configured == 1u &&
        ready->pci_memory_space_enabled == 1u &&
        ready->pci_bus_master_enabled == 1u &&
        ready->completion_path_ready == 1u &&
        ready->configured_queue_count != 0u;
}

int nus_virtio_pci_set_driver_ok(
    const nus_virtio_pci_common_io *common,
    const nus_virtio_pci_driver_ready *ready,
    uint8_t *verified_status) {
    uint8_t status = 0u;
    uint8_t after = 0u;
    const uint8_t required =
        (uint8_t)(NUS_VIRTIO_STATUS_ACKNOWLEDGE |
                  NUS_VIRTIO_STATUS_DRIVER |
                  NUS_VIRTIO_STATUS_FEATURES_OK);
    const uint8_t forbidden =
        (uint8_t)(NUS_VIRTIO_STATUS_FAILED |
                  NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET |
                  NUS_VIRTIO_STATUS_DRIVER_OK);

    if (verified_status == 0) return -1;
    *verified_status = 0u;
    if (common == 0 || common->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH ||
        common->read == 0 || common->write == 0) return -2;
    /* Reject incomplete caller evidence before touching device registers. */
    if (!all_ready(ready)) return -3;
    if (read_status(common, &status) != 0) return -4;
    if ((status & required) != required || (status & forbidden) != 0u)
        return -5;

    if (write_status(common,
            (uint8_t)(status | NUS_VIRTIO_STATUS_DRIVER_OK)) != 0)
        return -6;
    if (read_status(common, &after) != 0) return -7;
    *verified_status = after;
    if ((after & NUS_VIRTIO_STATUS_DRIVER_OK) == 0u ||
        (after & (NUS_VIRTIO_STATUS_FAILED |
                  NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET)) != 0u)
        return -8;
    return 0;
}
