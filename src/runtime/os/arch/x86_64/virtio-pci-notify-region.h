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
