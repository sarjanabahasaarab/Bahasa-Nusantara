#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_RESOURCES_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_RESOURCES_H

#include "virtio-block-pci-discovery.h"

typedef enum {
    NUS_VIRTIO_BLK_PCI_RESOURCES_OK = 0,
    NUS_VIRTIO_BLK_PCI_RESOURCES_INVALID = -1,
    NUS_VIRTIO_BLK_PCI_RESOURCES_NOT_QUIESCED = -2,
    NUS_VIRTIO_BLK_PCI_RESOURCES_IDENTITY = -3,
    NUS_VIRTIO_BLK_PCI_RESOURCES_CAPABILITIES = -4,
    NUS_VIRTIO_BLK_PCI_RESOURCES_BAR_PROBE = -5,
    NUS_VIRTIO_BLK_PCI_RESOURCES_BAR_LAYOUT = -6,
    NUS_VIRTIO_BLK_PCI_RESOURCES_CAPABILITY_RANGE = -7,
    NUS_VIRTIO_BLK_PCI_RESOURCES_BUS_MASTER = -8
} nus_virtio_blk_pci_resources_result;

typedef struct {
    uint64_t trusted_bar_sizes[NUS_PCI_CONFIG_BAR_COUNT];
    uint8_t referenced_bar_mask;
    uint8_t validated;
    uint8_t bus_master_left_disabled;
    int bar_probe_status;
} nus_virtio_blk_pci_resources_report;

/*
 * Derive trusted BAR sizes for a previously discovered modern VirtIO Block
 * function. This is the only layer that performs PCI BAR sizing writes:
 * it requires explicit caller-provided quiescence evidence, delegates to the
 * guarded PCI probe (which disables decode + Bus Master and restores BARs),
 * validates every required capability against the measured memory BAR, and
 * verifies Bus Master remains disabled.
 *
 * The result can be passed unchanged to virtio-block-pci-mmio-owner_init().
 * This function does not assign BAR addresses, map MMIO, negotiate features,
 * allocate DMA, or activate the device. The caller must serialize PCI config
 * space and guarantee no driver/interrupt/DMA activity during the probe.
 */
nus_virtio_blk_pci_resources_result nus_virtio_blk_pci_probe_resources(
    nus_pci_cf8cfc *pci,
    const nus_pci_io16 *io16,
    const nus_virtio_blk_pci_candidate *candidate,
    uint8_t device_quiesced,
    nus_virtio_blk_pci_resources_report *report);

#endif
