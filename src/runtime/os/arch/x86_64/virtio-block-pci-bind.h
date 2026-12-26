#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_BIND_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_BIND_H

#include <stdint.h>
#include "virtio-block-capability-map.h"
#include "virtio-block-pci-discovery.h"
#include "virtio-pci-mapped-common.h"
#include "virtio-pci-notify-region.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Long-lived, caller-owned, zero-initialized view of one discovered modern VirtIO Block
 * function. An initialized binding must not be reinitialized or overwritten. Every pointer in this object refers to storage embedded here.
 * The platform MMIO mapper must return stable device-memory mappings that
 * remain valid for the lifetime of this object; it owns mapping reclamation.
 */
typedef struct nus_virtio_blk_pci_binding {
    nus_virtio_blk_capability_regions config_regions;
    nus_virtio_mmio_region notify_region;
    nus_virtio_blk_mapped_config mapped_config;
    nus_virtio_blk_config_io config_io;
    nus_virtio_pci_common_io common_io;
    nus_virtio_pci_notify_binding notify_binding;
    nus_virtio_notify_io notify_io;
    uint8_t initialized;
} nus_virtio_blk_pci_binding;

/*
 * Bind an already discovered modern VirtIO Block capability set to validated
 * firmware-assigned BAR resources. PCI Memory Space Enable must already be
 * set by the PCI resource manager. This function maps only common_cfg,
 * device_cfg and notify subranges and binds read/write callback contexts.
 *
 * It does NOT enable Bus Mastering, allocate DMA, negotiate features,
 * configure queues, ring a doorbell, or perform disk I/O.
 *
 * map_mmio must create/reuse stable UC/device mappings and return an alias
 * valid for the lifetime of binding. Since the generic MMIO map API has no
 * unmap operation, successful partial mappings remain owned by the platform
 * mapper if a later mapping step fails.
 *
 * Returns 0 on success; negative values indicate invalid input, malformed
 * capability sets, BAR/resource validation failure, mapping failure or bind
 * failure. On failure the binding object is cleared.
 */
int nus_virtio_blk_pci_bind_mapped(
    const nus_virtio_pci_capability_set *capabilities,
    const nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT],
    nus_mmio_map_fn map_mmio,
    void *map_context,
    const nus_virtio_pci_notify_platform *notify_platform,
    nus_virtio_blk_pci_binding *binding);

#ifdef __cplusplus
}
#endif
#endif
