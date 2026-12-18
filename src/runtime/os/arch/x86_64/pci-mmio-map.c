#include "pci-mmio-map.h"

static void clear_mapping(nus_pci_mmio_mapping *m) {
    m->virtual_base = 0u;
    m->physical.base = 0u;
    m->physical.size = 0u;
    m->physical.last_byte = 0u;
    m->physical.physical_address_bits = 0u;
    m->state = NUS_PCI_MMIO_MAPPING_EMPTY;
}
static int valid_physical_range(const nus_pci_mmio_range *r) {
    uint64_t last;
    if (r == 0 || r->base == 0u || r->size == 0u ||
        r->physical_address_bits == 0u || r->physical_address_bits > 64u)
        return 0;
    if ((r->base & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) != 0u ||
        (r->size & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) != 0u ||
        r->size - 1u > UINT64_MAX - r->base) return 0;
    last = r->base + r->size - 1u;
    if (last != r->last_byte) return 0;
    if (r->physical_address_bits < 64u &&
        last > ((UINT64_C(1) << r->physical_address_bits) - 1u)) return 0;
    return 1;
}
int nus_pci_mmio_mapping_create(const nus_pci_mmio_mapping_ops *ops,
    const nus_pci_mmio_range *physical, nus_pci_mmio_mapping *m) {
    uint64_t va = 0u;
    if (m == 0) return -1;
    clear_mapping(m);
    if (ops == 0 || physical == 0 || ops->reserve == 0 || ops->map == 0 ||
        ops->unmap == 0 || ops->release == 0 || !valid_physical_range(physical))
        return -1;
    m->ops = *ops;
    m->physical = *physical;
    if (ops->reserve(ops->context, physical->size,
                     NUS_PCI_MMIO_PAGE_SIZE, &va) != 0) return -2;
    m->virtual_base = va;
    m->state = NUS_PCI_MMIO_MAPPING_RESERVED;
    if (va == 0u || (va & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) != 0u) {
        if (ops->release(ops->context, va, physical->size) != 0) return -4;
        clear_mapping(m);
        return -2;
    }
    if (ops->map(ops->context, va, physical->base, physical->size,
                 NUS_PCI_MMIO_CACHE_DEVICE) != 0) {
        m->state = NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED;
        if (ops->unmap(ops->context, va, physical->size) != 0) return -4;
        m->state = NUS_PCI_MMIO_MAPPING_RESERVED;
        if (ops->release(ops->context, va, physical->size) != 0) return -5;
        clear_mapping(m);
        return -3;
    }
    m->state = NUS_PCI_MMIO_MAPPING_ACTIVE;
    return 0;
}
int nus_pci_mmio_mapping_destroy(nus_pci_mmio_mapping *m) {
    if (m == 0) return -1;
    if (m->state == NUS_PCI_MMIO_MAPPING_EMPTY) return 0;
    if (m->state == NUS_PCI_MMIO_MAPPING_ACTIVE ||
        m->state == NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED) {
        if (m->ops.unmap(m->ops.context, m->virtual_base,
                         m->physical.size) != 0) {
            m->state = NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED;
            return -2;
        }
        m->state = NUS_PCI_MMIO_MAPPING_RESERVED;
    }
    if (m->state != NUS_PCI_MMIO_MAPPING_RESERVED) return -1;
    if (m->ops.release(m->ops.context, m->virtual_base,
                       m->physical.size) != 0) return -3;
    clear_mapping(m);
    return 0;
}
