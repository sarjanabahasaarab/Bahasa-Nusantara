#include "virtio-pci-startup.h"
#include "virtio-pci-features.h"
#include "virtio-pci-reset.h"
int nus_virtio_pci_startup_negotiate(
    const nus_virtio_pci_common_io *common, uint8_t device_quiesced,
    uint32_t reset_poll_limit, uint64_t driver_features,
    uint64_t required_features, nus_virtio_pci_startup_result *result) {
    uint8_t status = 0u;
    uint64_t accepted = 0u;
    if (result == 0) return -1;
    result->reset_verified = 0u;
    result->driver_handshake_verified = 0u;
    result->features_verified = 0u;
    result->final_status = 0u;
    result->accepted_features = 0u;
    if (device_quiesced != 1u) return -2;
    if (common == 0 || common->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH ||
        common->read == 0 || common->write == 0) return -3;
    if (reset_poll_limit == 0u) return -4;
    if ((required_features & ~driver_features) != 0u) return -5;
    if (nus_virtio_pci_reset_device(common, reset_poll_limit, &status) != 0)
        return -10;
    if (status != 0u) return -11;
    result->reset_verified = 1u;
    if (nus_virtio_pci_begin_driver(common, &status) != 0) return -20;
    if (status != (uint8_t)(NUS_VIRTIO_STATUS_ACKNOWLEDGE |
                            NUS_VIRTIO_STATUS_DRIVER)) return -21;
    result->driver_handshake_verified = 1u;
    if (nus_virtio_pci_negotiate_features(common, driver_features,
                                          required_features, &accepted) != 0)
        return -30;
    if (accepted != driver_features) return -31;
    result->features_verified = 1u;
    result->accepted_features = accepted;
    result->final_status = (uint8_t)(status | NUS_VIRTIO_STATUS_FEATURES_OK);
    return 0;
}
