#ifndef NUSANTARA_X86_64_PCI_MMIO_RANGE_H
#define NUSANTARA_X86_64_PCI_MMIO_RANGE_H

#include "pci-config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_pci_mmio_range {
    uint64_t base;
    uint64_t size;
    uint64_t last_byte;
    uint8_t physical_address_bits;
} nus_pci_mmio_range;

/* Validate a firmware-assigned memory BAR against a trusted, externally
 * established size and CPU physical-address width. The size is NOT derived
 * from BAR probing. Requires a power-of-two size and naturally aligned base.
 * Does not map memory, enable decoding, reserve address space, or dereference.
 * Returns 0 valid, -1 invalid arguments, -2 not an assigned memory BAR,
 * -3 invalid size/alignment, or -4 arithmetic/address-width overflow. */
int nus_pci_validate_mmio_bar_range(
    const nus_pci_bar_info *bar, uint64_t trusted_size,
    uint8_t physical_address_bits, nus_pci_mmio_range *range);

#ifdef __cplusplus
}
#endif
#endif
