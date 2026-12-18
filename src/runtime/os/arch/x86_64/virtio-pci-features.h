#ifndef NUSANTARA_X86_64_VIRTIO_PCI_FEATURES_H
#define NUSANTARA_X86_64_VIRTIO_PCI_FEATURES_H
#include <stdint.h>
#include "virtio-pci-common.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_VIRTIO_STATUS_ACKNOWLEDGE 0x01u
#define NUS_VIRTIO_STATUS_DRIVER 0x02u
#define NUS_VIRTIO_STATUS_DRIVER_OK 0x04u
#define NUS_VIRTIO_STATUS_FEATURES_OK 0x08u
#define NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET 0x40u
#define NUS_VIRTIO_STATUS_FAILED 0x80u
int nus_virtio_pci_negotiate_features(const nus_virtio_pci_common_io *common, uint64_t driver_features, uint64_t required_features, uint64_t *accepted_features);
/* Returns 1 only if the bit is present in the live driver-feature register and
 * the device is FEATURES_OK + DRIVER_OK; 0 if unavailable, negative on I/O error. */
int nus_virtio_pci_has_negotiated_feature(const nus_virtio_pci_common_io *common, uint8_t feature_bit);
#ifdef __cplusplus
}
#endif
#endif
