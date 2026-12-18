#include "pci-mmio-map.h"

static void clear_mapping(nus_pci_mmio_mapping *mapping) {
    mapping->virtual_base = 0u;
    mapping->physical.base = 0u;
    mapping->physical.size = 0u;
    mapping->physical.last_byte = 0u;
    mapping->physical.physical_address_bits = 0u;
    mapping->state = NUS_PCI_MMIO_MAPPING_EMPTY;
}

static int valid_physical_range(const nus_pci_mmio_range *range) {
    uint64_t last;

    if (range == 0 || range->base == 0u || range->size == 0u ||
        range->physical_address_bits == 0u ||
        range->physical_address_bits > 64u) return 0;
    if ((range->base & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) != 0u ||
        (range->size & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) != 0u) return 0;
    if (range->size - 1u > UINT64_MAX - range->base) return 0;
    last = range->base + range->size - 1u;
    if (last != range->last_byte) return 0;
    if (range->physical_address_bits < 64u &&
        last > ((UINT64_C(1) << range->physical_address_bits) - 1u))
        return 0;
    return 1;
}

int nus_pci_mmio_mapping_create(
    const nus_pci_mmio_mapping_ops *ops,
    const nus_pci_mmio_range *physical,
    nus_pci_mmio_mapping *mapping) {
    uint64_t virtual_base = 0u;

    if (mapping == 0) return -1;
    clear_mapping(mapping);
    if (ops == 0 || physical == 0 ||
        ops->reserve == 0 || ops->map == 0 ||
        ops->unmap == 0 || ops->release == 0 ||
        !valid_physical_range(physical)) return -1;

    mapping->ops = *ops;
    mapping->physical = *physical;
    if (ops->reserve(ops->context, physical->size,
                     NUS_PCI_MMIO_PAGE_SIZE, &virtual_base) != 0)
        return -2;
    if (virtual_base == 0u ||
        (virtual_base & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) != 0u) {
        if (virtual_base != 0u) {
            mapping->virtual_base = virtual_base;
            mapping->state = NUS_PCI_MMIO_MAPPING_RESERVED;
            if (ops->release(ops->context, virtual_base,
                             physical->size) != 0) return -4;
        }
        clear_mapping(mapping);
        return -2;
    }

    mapping->virtual_base = virtual_base;
    mapping->state = NUS_PCI_MMIO_MAPPING_RESERVED;
    if (ops->map(ops->context, virtual_base, physical->base,
                 physical->size, NUS_PCI_MMIO_CACHE_DEVICE) != 0) {
        if (ops->release(ops->context, virtual_base,
                         physical->size) != 0) return -4;
        clear_mapping(mapping);
        return -3;
    }

    mapping->state = NUS_PCI_MMIO_MAPPING_ACTIVE;
    return 0;
}

int nus_pci_mmio_mapping_destroy(nus_pci_mmio_mapping *mapping) {
    if (mapping == 0) return -1;
    if (mapping->state == NUS_PCI_MMIO_MAPPING_EMPTY) return 0;
    if (mapping->state != NUS_PCI_MMIO_MAPPING_RESERVED &&
        mapping->state != NUS_PCI_MMIO_MAPPING_ACTIVE) return -1;

    if (mapping->state == NUS_PCI_MMIO_MAPPING_ACTIVE) {
        if (mapping->ops.unmap(mapping->ops.context,
                               mapping->virtual_base,
                               mapping->physical.size) != 0) return -2;
        mapping->state = NUS_PCI_MMIO_MAPPING_RESERVED;
    }

    if (mapping->ops.release(mapping->ops.context,
                             mapping->virtual_base,
                             mapping->physical.size) != 0) return -3;
    clear_mapping(mapping);
    return 0;
}
