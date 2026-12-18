#ifndef NUSANTARA_X86_64_VIRTIO_PCI_RESET_H
#define NUSANTARA_X86_64_VIRTIO_PCI_RESET_H
#include <stdint.h>
#include "virtio-pci-common.h"
#include "virtio-pci-features.h"
#ifdef __cplusplus
extern "C" {
#endif
/*
 * Reset is destructive to all device queues and in-flight requests. The caller
 * MUST quiesce the device and ensure no request is outstanding before calling.
 * poll_limit is a finite number of status reads; zero is rejected.
 */
int nus_virtio_pci_reset_device(const nus_virtio_pci_common_io *common,
                                uint32_t poll_limit,
                                uint8_t *verified_status);
/*
 * Start a fresh driver handshake after a verified reset: write ACKNOWLEDGE,
 * read it back, then write DRIVER and read it back. Does not negotiate
 * features, configure queues, enable PCI command bits, or set DRIVER_OK.
 */
int nus_virtio_pci_begin_driver(const nus_virtio_pci_common_io *common,
                                uint8_t *verified_status);
#ifdef __cplusplus
}
#endif
#endif
