/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_MMIO_OWNER_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_MMIO_OWNER_H

#include <stdint.h>
#include "pci-mmio-map.h"
#include "virtio-mmio-map.h"
#include "virtio-pci.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Owns one complete, page-mapped BAR range for each BAR referenced by the
 * common_cfg, device_cfg and notify capabilities of one modern VirtIO Block
 * function. Each used BAR has an independent mapping transaction context.
 *
 * The caller must zero-initialize this object and provide trusted BAR sizes
 * from the platform resource manager. BAR sizing writes are never performed.
 * Mapping ops and their contexts must remain valid until destroy succeeds.
 */
typedef struct nus_virtio_blk_pci_mmio_owner {
    nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT];
    nus_pci_mmio_mapping mappings[NUS_PCI_BAR_COUNT];
    uint8_t mapped_mask;
    uint8_t initialized;
    uint8_t faulted;
} nus_virtio_blk_pci_mmio_owner;

/*
 * Read firmware-programmed BAR bases, validate them against trusted sizes,
 * and map each unique BAR referenced by exactly one common_cfg, device_cfg
 * and notify capability. The entire BAR is mapped once; capability mapping
 * callbacks then return stable subrange aliases into that mapping.
 *
 * physical_address_bits must be in [12, 52]. mapping_ops contains one
 * independently owned transaction context per BAR index.
 *
 * Returns 0 on success; negative values indicate invalid input, malformed
 * capability set, BAR read/validation failure, mapping failure, or rollback
 * failure. If rollback fails, mapped_mask and mapping states are retained;
 * call destroy again after the platform mapping backend becomes operational.
 */
int nus_virtio_blk_pci_mmio_owner_init(
    nus_virtio_blk_pci_mmio_owner *owner,
    nus_pci_cf8cfc *pci,
    uint8_t bus, uint8_t device, uint8_t function, uint8_t header_type,
    const nus_virtio_pci_capability_set *capabilities,
    const uint64_t trusted_bar_sizes[NUS_PCI_BAR_COUNT],
    uint8_t physical_address_bits,
    const nus_pci_mmio_mapping_ops mapping_ops[NUS_PCI_BAR_COUNT]);

/* Compatible with nus_mmio_map_fn; returns a capability subrange alias only
 * when it lies wholly inside one currently owned BAR mapping. */
volatile uint8_t *nus_virtio_blk_pci_mmio_owner_map(
    void *context, uint64_t physical_address, uint32_t length);

/* Returns the stable BAR resource array while the owner is initialized. */
const nus_pci_bar_resource *nus_virtio_blk_pci_mmio_owner_bars(
    const nus_virtio_blk_pci_mmio_owner *owner);

/*
 * Unmap and release all owned BAR mappings. A failed unmap/release preserves
 * ownership metadata and can be retried. The caller must stop all MMIO users
 * before destroy; this module does not quiesce a device.
 */
int nus_virtio_blk_pci_mmio_owner_destroy(
    nus_virtio_blk_pci_mmio_owner *owner);

#ifdef __cplusplus
}
#endif
#endif
