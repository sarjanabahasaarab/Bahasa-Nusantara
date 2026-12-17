#include "virtio-mmio-map.h"

#include <stddef.h>
#include <stdint.h>

int nus_virtio_pci_map_capability(
    const nus_virtio_pci_capability *capability,
    const nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT],
    nus_mmio_map_fn map_mmio,
    void *map_context,
    nus_virtio_mmio_region *region) {
    const nus_pci_bar_resource *bar;
    uint64_t offset;
    uint64_t length;
    uint64_t physical;

    if (region == NULL) return -1;
    region->physical_address = 0u;
    region->length = 0u;
    region->virtual_address = NULL;

    if (capability == NULL || bars == NULL || map_mmio == NULL) return -2;
    if (capability->bar >= NUS_PCI_BAR_COUNT) return -3;
    if (capability->length == 0u) return -4;

    bar = &bars[capability->bar];
    if (bar->assigned == 0u || bar->size == 0u) return -5;
    if (bar->is_io != 0u) return -6;
    if (bar->is_64bit > 1u) return -7;

    offset = (uint64_t)capability->offset;
    length = (uint64_t)capability->length;
    if (offset > bar->size || length > bar->size - offset) return -8;
    if (bar->physical_base > UINT64_MAX - offset) return -9;
    physical = bar->physical_base + offset;
    if (physical > UINT64_MAX - length) return -9;

    region->virtual_address = map_mmio(map_context, physical,
                                        capability->length);
    if (region->virtual_address == NULL) return -10;

    region->physical_address = physical;
    region->length = capability->length;
    return 0;
}
