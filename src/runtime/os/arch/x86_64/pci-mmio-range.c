#include "pci-mmio-range.h"

int nus_pci_validate_mmio_bar_range(
    const nus_pci_bar_info *bar, uint64_t trusted_size,
    uint8_t physical_address_bits, nus_pci_mmio_range *range) {
    uint64_t last_byte;
    uint64_t maximum_address;

    if (range == 0) return -1;
    range->base = 0u;
    range->size = 0u;
    range->last_byte = 0u;
    range->physical_address_bits = 0u;

    if (bar == 0 || physical_address_bits == 0u ||
        physical_address_bits > 64u) return -1;
    if (bar->assigned != 1u || bar->is_io != 0u ||
        bar->physical_base == 0u) return -2;
    if (trusted_size == 0u ||
        (trusted_size & (trusted_size - 1u)) != 0u ||
        (bar->physical_base & (trusted_size - 1u)) != 0u) return -3;

    if (trusted_size - 1u > UINT64_MAX - bar->physical_base)
        return -4;
    last_byte = bar->physical_base + trusted_size - 1u;

    maximum_address = physical_address_bits == 64u
        ? UINT64_MAX
        : ((UINT64_C(1) << physical_address_bits) - 1u);
    if (last_byte > maximum_address) return -4;

    range->base = bar->physical_base;
    range->size = trusted_size;
    range->last_byte = last_byte;
    range->physical_address_bits = physical_address_bits;
    return 0;
}
