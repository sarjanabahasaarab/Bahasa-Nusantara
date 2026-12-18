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

int nus_virtio_pci_map_configured_bar(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    uint8_t header_type, uint8_t bar_index, uint64_t resource_size,
    const nus_virtio_pci_capability *capability,
    nus_mmio_map_fn map_mmio, void *map_context,
    nus_virtio_mmio_region *region) {
    nus_pci_bar_info decoded;
    nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT] = {{0u}};
    int result;

    if (region == NULL) return -1;
    region->physical_address = 0u;
    region->length = 0u;
    region->virtual_address = NULL;

    if (pci == NULL || capability == NULL || map_mmio == NULL)
        return -2;
    if (bar_index >= NUS_PCI_BAR_COUNT || capability->bar != bar_index)
        return -3;
    if (resource_size == 0u) return -4;

    result = nus_pci_cf8cfc_read_bar(pci, bus, device, function,
                                     header_type, bar_index, &decoded);
    if (result != 0) return -10 + result;
    if (decoded.assigned == 0u || decoded.is_io != 0u) return -5;

    bars[bar_index].physical_base = decoded.physical_base;
    bars[bar_index].size = resource_size;
    bars[bar_index].assigned = decoded.assigned;
    bars[bar_index].is_io = decoded.is_io;
    bars[bar_index].is_64bit = decoded.is_64bit;

    return nus_virtio_pci_map_capability(capability, bars, map_mmio,
                                          map_context, region);
}
