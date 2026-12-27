#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_DECODE_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_DECODE_H
#include <stdint.h>
#include "pci-config.h"
#include "virtio-block-pci-bind.h"
#include "virtio-block-pci-mmio-owner.h"

typedef enum {
    NUS_VIRTIO_PCI_DECODE_OK = 0,
    NUS_VIRTIO_PCI_DECODE_INVALID = -1,
    NUS_VIRTIO_PCI_DECODE_IDENTITY = -2,
    NUS_VIRTIO_PCI_DECODE_MAPPING = -3,
    NUS_VIRTIO_PCI_DECODE_ENABLE = -4
} nus_virtio_pci_decode_result;

/* Enable PCI Memory Space only after the stable BAR owner and all three
 * VirtIO capability mappings/callbacks have been published. This function
 * never enables Bus Master; DMA and queue readiness remain a separate gate.
 * The caller must serialize device lifecycle and prevent concurrent teardown. */
nus_virtio_pci_decode_result nus_virtio_blk_enable_memory_decode(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_virtio_blk_pci_mmio_owner *owner,
    const nus_virtio_blk_pci_binding *binding);
#endif
