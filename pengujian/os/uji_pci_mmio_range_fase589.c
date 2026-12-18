#include "../../src/runtime/os/arch/x86_64/pci-mmio-range.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    nus_pci_bar_info bar = {UINT64_C(0xFEBF0000), 1u, 0u, 0u, 0u};
    nus_pci_mmio_range range;

    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 32u,
                                           &range) == 0);
    assert(range.base == UINT64_C(0xFEBF0000));
    assert(range.size == 0x10000u);
    assert(range.last_byte == UINT64_C(0xFEBFFFFF));
    assert(range.physical_address_bits == 32u);

    assert(nus_pci_validate_mmio_bar_range(&bar, 0x20000u, 32u,
                                           &range) == -3);
    assert(range.base == 0u);

    assert(nus_pci_validate_mmio_bar_range(&bar, 0x18000u, 32u,
                                           &range) == -3);
    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 31u,
                                           &range) == -4);

    bar.is_io = 1u;
    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 64u,
                                           &range) == -2);
    bar.is_io = 0u;
    bar.assigned = 0u;
    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 64u,
                                           &range) == -2);

    bar.assigned = 1u;
    bar.physical_base = UINT64_MAX - 0xFFFFu;
    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 64u,
                                           &range) == 0);
    assert(range.last_byte == UINT64_MAX);

    bar.physical_base = UINT64_C(0x100000000);
    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 64u,
                                           &range) == 0);
    assert(range.last_byte == UINT64_C(0x10000FFFF));

    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 0u,
                                           &range) == -1);
    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 65u,
                                           &range) == -1);
    assert(nus_pci_validate_mmio_bar_range(&bar, 0u, 64u,
                                           &range) == -3);
    assert(nus_pci_validate_mmio_bar_range(&bar, 3u, 64u,
                                           &range) == -3);
    assert(nus_pci_validate_mmio_bar_range(&bar, 0x10000u, 64u,
                                           0) == -1);

    puts("[LULUS] Phase 589 PCI MMIO BAR range validation");
    return 0;
}
