#ifndef NUSANTARA_X86_64_VIRTIO_MMIO_MAP_H
#define NUSANTARA_X86_64_VIRTIO_MMIO_MAP_H

#include <stdint.h>
#include "virtio-pci.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_PCI_BAR_COUNT 6u

typedef struct nus_pci_bar_resource {
    uint64_t physical_base;
    uint64_t size;
    uint8_t assigned;
    uint8_t is_io;
    uint8_t is_64bit;
} nus_pci_bar_resource;

typedef volatile uint8_t *(*nus_mmio_map_fn)(void *context,
                                              uint64_t physical_address,
                                              uint32_t length);

typedef struct nus_virtio_mmio_region {
    uint64_t physical_address;
    uint32_t length;
    volatile uint8_t *virtual_address;
} nus_virtio_mmio_region;

/*
 * Validate a firmware-assigned memory BAR and map only the subrange named by
 * a previously parsed VirtIO PCI capability. Does not probe/resize BARs,
 * change PCI command bits, enable bus mastering, or create DMA mappings.
 */
int nus_virtio_pci_map_capability(
    const nus_virtio_pci_capability *capability,
    const nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT],
    nus_mmio_map_fn map_mmio,
    void *map_context,
    nus_virtio_mmio_region *region);

#ifdef __cplusplus
}
#endif
#endif
