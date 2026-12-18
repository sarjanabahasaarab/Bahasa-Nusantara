#ifndef NUSANTARA_X86_64_VIRTIO_PCI_LIFECYCLE_H
#define NUSANTARA_X86_64_VIRTIO_PCI_LIFECYCLE_H

#include <stdint.h>
#include "virtio-pci-common.h"
#include "virtio-pci-features.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Caller-supplied evidence required before transitioning a VirtIO PCI device
 * to DRIVER_OK. These are assertions by the integration layer, not hardware
 * discovery; the caller must only set a field after verifying that condition.
 */
typedef struct nus_virtio_pci_driver_ready {
    uint8_t device_identified;
    uint8_t common_config_mapped;
    uint8_t features_negotiated;
    uint8_t dma_buffers_ready;
    uint8_t queues_configured;
    uint8_t pci_memory_space_enabled;
    uint8_t pci_bus_master_enabled;
    uint8_t completion_path_ready;
    uint16_t configured_queue_count;
} nus_virtio_pci_driver_ready;

/*
 * Set VirtIO device_status.DRIVER_OK only when all readiness assertions are
 * exactly 1 and at least one queue is configured. The current status must
 * contain ACKNOWLEDGE, DRIVER and FEATURES_OK, and must not contain FAILED,
 * DEVICE_NEEDS_RESET or DRIVER_OK.
 *
 * This function verifies status readback. It does not itself map resources,
 * negotiate features, configure queues, enable PCI command bits, establish
 * DMA coherency, or install an interrupt handler.
 *
 * Returns 0 on verified DRIVER_OK; negative values indicate rejection/error.
 */
int nus_virtio_pci_set_driver_ok(
    const nus_virtio_pci_common_io *common,
    const nus_virtio_pci_driver_ready *ready,
    uint8_t *verified_status);

#ifdef __cplusplus
}
#endif
#endif
