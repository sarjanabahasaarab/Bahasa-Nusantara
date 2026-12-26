#ifndef NUSANTARA_X86_64_VIRTIO_PCI_NOTIFY_REGION_H
#define NUSANTARA_X86_64_VIRTIO_PCI_NOTIFY_REGION_H

#include <stdint.h>
#include "virtio-mmio-map.h"
#include "virtio-pci-notify.h"
#include "virtio-pci.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*nus_virtio_mmio_write16_fn)(
    void *context, volatile uint8_t *mapped_base,
    uint32_t offset, uint16_t value);
typedef int (*nus_virtio_mmio_write_barrier_fn)(void *context);

typedef struct nus_virtio_pci_notify_platform {
    nus_virtio_mmio_write16_fn write16;
    nus_virtio_mmio_write_barrier_fn write_barrier;
    void *context;
} nus_virtio_pci_notify_platform;

/* Caller-owned persistent binding; region and platform callback context must
 * outlive every notification made through the resulting nus_virtio_notify_io. */
typedef struct nus_virtio_pci_notify_binding {
    const nus_virtio_mmio_region *region;
    nus_virtio_mmio_write16_fn write16;
    nus_virtio_mmio_write_barrier_fn write_barrier;
    void *platform_context;
} nus_virtio_pci_notify_binding;

/* Build a persistent notify callback context suitable for long-lived block
 * devices. binding_out and notify_out must be disjoint from each other and
 * from all input descriptors. */
int nus_virtio_pci_notify_bind_mapped_region(
    const nus_virtio_pci_capability *capability,
    const nus_virtio_mmio_region *region,
    const nus_virtio_pci_notify_platform *platform,
    nus_virtio_pci_notify_binding *binding_out,
    nus_virtio_notify_io *notify_out);

/*
 * Connect a parsed VirtIO PCI notify capability and its already mapped BAR
 * subrange to the bounded queue-notification contract. The platform callbacks
 * must provide correctly ordered MMIO access for the target architecture.
 * This function does not map BARs, negotiate features, or perform DMA.
 */
int nus_virtio_pci_notify_mapped_queue(
    const nus_virtio_pci_capability *capability,
    const nus_virtio_mmio_region *region,
    const nus_virtio_pci_notify_platform *platform,
    const nus_virtio_pci_queue_config *queue);

#ifdef __cplusplus
}
#endif
#endif
