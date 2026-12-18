#ifndef NUSANTARA_X86_64_VIRTIO_PCI_STARTUP_H
#define NUSANTARA_X86_64_VIRTIO_PCI_STARTUP_H
#include <stdint.h>
#include "virtio-pci-common.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct nus_virtio_pci_startup_result {
    uint8_t reset_verified;
    uint8_t driver_handshake_verified;
    uint8_t features_verified;
    uint8_t final_status;
    uint64_t accepted_features;
} nus_virtio_pci_startup_result;
/*
 * Ordered reset, ACKNOWLEDGE/DRIVER handshake, and feature negotiation.
 * Caller MUST stop submissions and drain or safely abandon all outstanding
 * requests before asserting device_quiesced == 1. Reset destroys queue state.
 * This routine does not discover PCI, map BARs, enable PCI command bits,
 * allocate/map DMA, configure queues, install completion handling, notify,
 * or set DRIVER_OK. Those remain later lifecycle stages.
 * Returns 0 only after verified reset, handshake, and FEATURES_OK readback.
 */
int nus_virtio_pci_startup_negotiate(
    const nus_virtio_pci_common_io *common,
    uint8_t device_quiesced,
    uint32_t reset_poll_limit,
    uint64_t driver_features,
    uint64_t required_features,
    nus_virtio_pci_startup_result *result);
#ifdef __cplusplus
}
#endif
#endif
