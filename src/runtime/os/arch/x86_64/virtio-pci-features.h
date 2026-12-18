#ifndef NUSANTARA_X86_64_VIRTIO_PCI_FEATURES_H
#define NUSANTARA_X86_64_VIRTIO_PCI_FEATURES_H

#include <stdint.h>
#include "virtio-pci-common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_STATUS_ACKNOWLEDGE 0x01u
#define NUS_VIRTIO_STATUS_DRIVER      0x02u
#define NUS_VIRTIO_STATUS_DRIVER_OK   0x04u
#define NUS_VIRTIO_STATUS_FEATURES_OK 0x08u
#define NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET 0x40u
#define NUS_VIRTIO_STATUS_FAILED     0x80u

/*
 * Negotiate a strict driver-supported feature mask against the device's
 * 64-bit offered feature set through the PCI common configuration capability.
 *
 * Preconditions: the device has already been reset and the driver has set
 * ACKNOWLEDGE and DRIVER in device_status. This function never resets the
 * device, sets DRIVER_OK, enables PCI bus mastering, or maps DMA memory.
 *
 * Every bit in driver_features must be offered by the device. Every bit in
 * required_features must also be present in driver_features. FEATURES_OK is
 * set only after both 32-bit feature words have been programmed and is then
 * read back to detect device rejection.
 */
int nus_virtio_pci_negotiate_features(
    const nus_virtio_pci_common_io *common,
    uint64_t driver_features,
    uint64_t required_features,
    uint64_t *accepted_features);

#ifdef __cplusplus
}
#endif
#endif
