#include "../../src/runtime/os/arch/x86_64/mmio-virtual-address-pci-adapter.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_lock { int held; } fake_lock;
typedef struct fake_pt {
    unsigned int maps;
    unsigned int unmaps;
    uint64_t last_va;
    uint64_t last_pa;
    uint64_t last_size;
} fake_pt;

static int lock_manager(void *context) {
    fake_lock *lock = (fake_lock *)context;
    if (lock->held != 0) return -1;
    lock->held = 1;
    return 0;
}
static void unlock_manager(void *context) {
    fake_lock *lock = (fake_lock *)context;
    assert(lock->held == 1);
    lock->held = 0;
}
static int map_page_table(void *context, uint64_t va, uint64_t pa,
                          uint64_t size, uint8_t cache) {
    fake_pt *pt = (fake_pt *)context;
    assert(cache == NUS_PCI_MMIO_CACHE_DEVICE);
    assert((va & 4095u) == 0u && (pa & 4095u) == 0u);
    ++pt->maps; pt->last_va = va; pt->last_pa = pa; pt->last_size = size;
    return 0;
}
static int unmap_page_table(void *context, uint64_t va, uint64_t size) {
    fake_pt *pt = (fake_pt *)context;
    assert(va == pt->last_va && size == pt->last_size);
    ++pt->unmaps;
    return 0;
}
int main(void) {
    nus_mmio_va_manager manager = {0};
    nus_mmio_va_pci_adapter adapter = {0};
    nus_pci_mmio_mapping_ops ops = {0};
    nus_pci_mmio_mapping mapping;
    nus_pci_mmio_range physical = {
        UINT64_C(0xFEBF0000), UINT64_C(0x2000),
        UINT64_C(0xFEBF1FFF), 32u
    };
    fake_lock lock = {0};
    fake_pt pt = {0};
    uint64_t stale_token;
    uint64_t stale_base;

    assert(nus_mmio_va_manager_init(
        &manager, UINT64_C(0x40000000), UINT64_C(0x100000),
        &lock, lock_manager, unlock_manager) == NUS_MMIO_VA_OK);
    assert(nus_mmio_va_pci_adapter_init(
        &adapter, &manager, &pt, map_page_table, unmap_page_table) == 0);
    assert(nus_mmio_va_pci_adapter_mapping_ops_init(&adapter, &ops) == 0);

    nus_pci_mmio_mapping_init(&mapping);
    assert(nus_pci_mmio_mapping_create(&ops, &physical, &mapping) == 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_ACTIVE);
    assert(mapping.virtual_base == UINT64_C(0x40000000));
    assert(mapping.reservation_token != 0u);
    stale_token = mapping.reservation_token;
    stale_base = mapping.virtual_base;
    assert(pt.maps == 1u && pt.unmaps == 0u);

    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert(pt.unmaps == 1u);

    /* Reuse the exact VA/size, then prove the old token cannot free it. */
    assert(nus_pci_mmio_mapping_create(&ops, &physical, &mapping) == 0);
    assert(mapping.virtual_base == stale_base);
    assert(mapping.reservation_token != stale_token);
    assert(ops.release_owned(ops.context, stale_base, physical.size,
                             stale_token) != 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_ACTIVE);
    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);
    assert(lock.held == 0);
    puts("[LULUS] Phase 654 MMIO VA manager to PCI mapping adapter");
    return 0;
}
