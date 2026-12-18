#include "../../src/runtime/os/arch/x86_64/pci-mmio-map.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_mapper {
    int reserve_result;
    int map_result;
    int unmap_result;
    int release_result;
    unsigned int reserves;
    unsigned int maps;
    unsigned int unmaps;
    unsigned int releases;
    uint64_t next_virtual;
    uint8_t last_cache_policy;
} fake_mapper;

static int reserve(void *context, uint64_t size, uint64_t alignment,
                   uint64_t *virtual_base) {
    fake_mapper *f = (fake_mapper *)context;
    assert(size == 0x2000u);
    assert(alignment == NUS_PCI_MMIO_PAGE_SIZE);
    ++f->reserves;
    *virtual_base = f->next_virtual;
    return f->reserve_result;
}
static int map_range(void *context, uint64_t va, uint64_t pa,
                     uint64_t size, uint8_t cache_policy) {
    fake_mapper *f = (fake_mapper *)context;
    assert(va == f->next_virtual);
    assert(pa == UINT64_C(0xFEBF0000));
    assert(size == 0x2000u);
    ++f->maps;
    f->last_cache_policy = cache_policy;
    return f->map_result;
}
static int unmap_range(void *context, uint64_t va, uint64_t size) {
    fake_mapper *f = (fake_mapper *)context;
    assert(va == f->next_virtual);
    assert(size == 0x2000u);
    ++f->unmaps;
    return f->unmap_result;
}
static int release_range(void *context, uint64_t va, uint64_t size) {
    fake_mapper *f = (fake_mapper *)context;
    assert(va == f->next_virtual);
    assert(size == 0x2000u);
    ++f->releases;
    return f->release_result;
}
static nus_pci_mmio_mapping_ops operations(fake_mapper *f) {
    nus_pci_mmio_mapping_ops ops = {
        f, reserve, map_range, unmap_range, release_range
    };
    return ops;
}
static nus_pci_mmio_range physical_range(void) {
    nus_pci_mmio_range r = {
        UINT64_C(0xFEBF0000), 0x2000u, UINT64_C(0xFEBF1FFF), 32u
    };
    return r;
}
static void init_fake(fake_mapper *f) {
    f->reserve_result = 0;
    f->map_result = 0;
    f->unmap_result = 0;
    f->release_result = 0;
    f->reserves = f->maps = f->unmaps = f->releases = 0u;
    f->next_virtual = UINT64_C(0xFFFF800000100000);
    f->last_cache_policy = 0u;
}

int main(void) {
    fake_mapper f;
    nus_pci_mmio_mapping_ops ops;
    nus_pci_mmio_range range = physical_range();
    nus_pci_mmio_mapping mapping;

    init_fake(&f); ops = operations(&f);
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_ACTIVE);
    assert(f.maps == 1u && f.last_cache_policy == NUS_PCI_MMIO_CACHE_DEVICE);
    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert(f.unmaps == 1u && f.releases == 1u);
    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);

    init_fake(&f); f.map_result = -1; ops = operations(&f);
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == -3);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert(f.releases == 1u);

    init_fake(&f); f.map_result = -1; f.release_result = -1;
    ops = operations(&f);
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == -4);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_RESERVED);
    f.release_result = 0;
    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);

    init_fake(&f); ops = operations(&f);
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == 0);
    f.unmap_result = -1;
    assert(nus_pci_mmio_mapping_destroy(&mapping) == -2);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_ACTIVE);
    f.unmap_result = 0; f.release_result = -1;
    assert(nus_pci_mmio_mapping_destroy(&mapping) == -3);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_RESERVED);
    f.release_result = 0;
    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);

    init_fake(&f); f.reserve_result = -1; ops = operations(&f);
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == -2);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);

    init_fake(&f); f.next_virtual = UINT64_C(0xFFFF800000100001);
    ops = operations(&f);
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == -2);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert(f.releases == 1u);

    init_fake(&f); f.next_virtual = 0u; ops = operations(&f);
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == -2);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert(f.releases == 1u);

    range.last_byte++;
    assert(nus_pci_mmio_mapping_create(&ops, &range, &mapping) == -1);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);

    puts("[LULUS] Phase 590 PCI MMIO mapping transaction");
    return 0;
}
