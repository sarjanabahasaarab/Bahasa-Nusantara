#ifndef NUSANTARA_X86_64_VIRTIO_PCI_ACTIVATE_H
#define NUSANTARA_X86_64_VIRTIO_PCI_ACTIVATE_H
#include <stdint.h>
#include "virtio-pci-common.h"
#include "virtio-pci-lifecycle.h"
#ifdef __cplusplus
extern "C" {
#endif
/*
 * Evidence supplied by the PCI/DMA integration layer. Every field must be
 * exactly 1; these are caller assertions, not hardware discovery or proof.
 * Queue zero is deliberately the only queue activated by this API.
 */
typedef struct nus_virtio_pci_activation_prerequisites {
    uint8_t device_identified;
    uint8_t common_config_mapped;
    uint8_t features_negotiated;
    uint8_t dma_buffers_ready;
    uint8_t pci_memory_space_enabled;
    uint8_t pci_bus_master_enabled;
    uint8_t completion_path_ready;
} nus_virtio_pci_activation_prerequisites;
/*
 * Configure queue zero, read it back, then request DRIVER_OK through the
 * existing lifecycle verifier. The caller must serialize common-config
 * queue_select access and ensure DMA addresses are device-visible/coherent.
 * If DRIVER_OK verification fails after queue enable, the queue remains
 * enabled; quiesce/reset the device before retrying.
 */
int nus_virtio_pci_activate_queue_zero(
    const nus_virtio_pci_common_io *common,
    const nus_virtio_pci_activation_prerequisites *prerequisites,
    uint16_t queue_size,
    uint64_t descriptor_address,
    uint64_t available_address,
    uint64_t used_address,
    nus_virtio_pci_queue_config *configured_queue,
    uint8_t *verified_status);
#ifdef __cplusplus
}
#endif
#endif
