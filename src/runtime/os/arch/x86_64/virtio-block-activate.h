#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_ACTIVATE_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_ACTIVATE_H
#include <stdint.h>
#include "pci-config.h"
#include "virtio-block-pci-decode.h"
#include "virtio-block-dma-resources.h"
#include "virtio-block-device.h"

typedef enum {
    NUS_VIRTIO_BLK_ACTIVATE_OK = 0,
    NUS_VIRTIO_BLK_ACTIVATE_INVALID = -1,
    NUS_VIRTIO_BLK_ACTIVATE_PCI = -2,
    NUS_VIRTIO_BLK_ACTIVATE_BINDING = -3,
    NUS_VIRTIO_BLK_ACTIVATE_RESOURCES = -4,
    NUS_VIRTIO_BLK_ACTIVATE_QUEUE = -5,
    NUS_VIRTIO_BLK_ACTIVATE_STATUS = -6,
    NUS_VIRTIO_BLK_ACTIVATE_BUS_MASTER = -7,
    NUS_VIRTIO_BLK_ACTIVATE_DRIVER_OK = -8
} nus_virtio_blk_activate_result;

typedef struct {
    uint8_t pci_identity_verified;
    uint8_t mmio_binding_verified;
    uint8_t dma_resources_verified;
    uint8_t queue_readback_verified;
    uint8_t features_ok_verified;
    uint8_t bus_master_enabled;
    uint8_t driver_ok_verified;
    uint8_t recovery_required;
} nus_virtio_blk_activate_report;

/* Final activation gate for an already negotiated, configured, single-queue
 * VirtIO Block device. It independently validates PCI identity, persistent
 * BAR mappings, exact adapter/resource bindings, queue registers and status.
 * Bus Master is enabled only after all checks pass; DRIVER_OK is written last.
 *
 * If anything fails after Bus Master activation, the function best-effort
 * disables Bus Master, marks adapter/resources FAULTED, and retains all DMA
 * allocations. This is not proof that in-flight DMA has drained. Caller must
 * reset/quiesce the device before reclaiming memory.
 * Caller serializes lifecycle and guarantees interrupts are not required for
 * this polling adapter. No disk I/O is submitted by this function. */
nus_virtio_blk_activate_result nus_virtio_blk_device_activate(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_virtio_blk_pci_mmio_owner *owner,
    const nus_virtio_blk_pci_binding *binding,
    nus_virtio_blk_dma_resources *resources,
    nus_virtio_blk_block_device *adapter,
    nus_virtio_blk_activate_report *report);
#endif
