#include "../../src/runtime/os/arch/x86_64/pci-mmio-x86-page-table.h"
#include "../../src/runtime/os/arch/x86_64/x86-page-table-pmm.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FRAME_COUNT 256u
typedef struct test_machine {
    _Alignas(4096) uint64_t tables[FRAME_COUNT][NUS_X86_64_PT_ENTRIES];
    nusantara_os_memory_extent_t extent;
    uint8_t bitmap[FRAME_COUNT / 4u];
    nusantara_os_physical_frame_allocator_t pmm;
    uint64_t next_va;
    unsigned int invalidations;
    unsigned int releases;
    unsigned int fail_resolve_on_invalidation;
    int fail_resolve;
} test_machine;
static test_machine machine;

static uint64_t *resolve_frame(void *context, uint64_t physical)
{
    test_machine *m = context;
    if (physical < m->extent.base ||
        physical >= m->extent.base + m->extent.length ||
        (physical & 4095u) != 0u) return 0;
    return m->tables[(physical - m->extent.base) / 4096u];
}
static int resolve_table(void *context, uint64_t physical, uint64_t **entries)
{
    test_machine *m = context;
    uint64_t *p;
    if (m->fail_resolve || entries == 0) return -1;
    p = resolve_frame(m, physical);
    if (p == 0) return -1;
    *entries = p;
    return 0;
}
static void invalidate(void *context, uint64_t va)
{
    test_machine *m = context;
    assert((va & 4095u) == 0u);
    ++m->invalidations;
    if (m->fail_resolve_on_invalidation != 0u &&
        m->invalidations == m->fail_resolve_on_invalidation)
        m->fail_resolve = 1;
}
static int invalidate_sync(void *context, uint64_t va)
{
    invalidate(context, va);
    return 0;
}
static int reserve_va(void *context, uint64_t size, uint64_t alignment,
                      uint64_t *base)
{
    test_machine *m = context;
    assert(size == 0x2000u && alignment == 4096u);
    *base = m->next_va;
    return 0;
}
static int release_va(void *context, uint64_t base, uint64_t size)
{
    test_machine *m = context;
    assert(base == m->next_va && size == 0x2000u);
    ++m->releases;
    return 0;
}
static uint64_t *leaf_table(test_machine *m, uint64_t root_pa, uint64_t va)
{
    uint64_t *table = resolve_frame(m, root_pa);
    unsigned int indexes[3] = {
        (unsigned int)((va >> 39) & 511u),
        (unsigned int)((va >> 30) & 511u),
        (unsigned int)((va >> 21) & 511u)
    };
    unsigned int i;
    for (i = 0u; i < 3u; ++i) {
        uint64_t entry = table[indexes[i]];
        assert((entry & NUS_X86_64_PTE_PRESENT) != 0u);
        table = resolve_frame(m, entry & NUS_X86_64_PTE_ADDRESS_MASK);
        assert(table != 0);
    }
    return table;
}

int main(void)
{
    nus_x86_64_page_table_pmm pmm_backend = { 0 };
    nus_x86_64_page_table_ops pt_ops;
    nus_x86_64_page_table_ops sync_only_ops;
    nus_pci_mmio_x86_page_table_backend range_backend;
    nus_pci_mmio_x86_page_table_backend sync_only_backend;
    nus_pci_mmio_mapping_ops sync_only_mapping_ops;
    nus_pci_mmio_mapping_ops mapping_ops;
    nus_pci_mmio_mapping mapping;
    nus_pci_mmio_range physical = {
        UINT64_C(0xFEBF0000), UINT64_C(0x2000),
        UINT64_C(0xFEBF1FFF), 36u
    };
    uint64_t root = 0u, free_before, *leaf;
    uint64_t va = UINT64_C(0xFFFF800000100000);
    uint64_t pte;

    memset(&machine, 0, sizeof(machine));
    machine.extent.base = UINT64_C(0x100000);
    machine.extent.length = FRAME_COUNT * UINT64_C(4096);
    assert(nusantara_os_pmm_init(&machine.pmm, &machine.extent, 1u,
        machine.bitmap, sizeof(machine.bitmap)) == NUSANTARA_OS_PMM_OK);
    assert(nusantara_os_pmm_allocate(&machine.pmm, &root) == NUSANTARA_OS_PMM_OK);
    assert(nus_x86_64_page_table_pmm_init(&pmm_backend, &machine.pmm,
        resolve_table, &machine, invalidate, &machine, &pt_ops) == 0);

    /* A backend with only the synchronous invalidation contract is valid. */
    sync_only_ops = pt_ops;
    sync_only_ops.invalidate_page = 0;
    sync_only_ops.invalidate_page_sync = invalidate_sync;
    assert(nus_pci_mmio_x86_page_table_ops_init(&sync_only_backend,
        &sync_only_ops, root, 36u, &machine, reserve_va, release_va,
        &sync_only_mapping_ops) == 0);

    machine.next_va = va;
    nus_pci_mmio_mapping_init(&mapping);
    assert(nus_pci_mmio_x86_page_table_ops_init(&range_backend, &pt_ops,
        root, 36u, &machine, reserve_va, release_va, &mapping_ops) == 0);

    free_before = nusantara_os_pmm_free_frames(&machine.pmm);
    assert(nus_pci_mmio_mapping_create(&mapping_ops, &physical, &mapping) == 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_ACTIVE);
    leaf = leaf_table(&machine, root, va);
    pte = leaf[(va >> 12) & 511u];
    assert((pte & NUS_X86_64_PTE_PRESENT) != 0u);
    assert((pte & NUS_X86_64_PTE_USER) == 0u);
    assert((pte & NUS_X86_64_PTE_NO_EXECUTE) != 0u);
    assert((pte & (NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_PWT)) ==
        (NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_PWT));
    assert((pte & NUS_X86_64_PTE_ADDRESS_MASK) == physical.base);
    assert((leaf[((va + 4096u) >> 12) & 511u] &
        NUS_X86_64_PTE_ADDRESS_MASK) == physical.base + 4096u);
    assert(machine.invalidations == 2u);

    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert(machine.invalidations == 7u && machine.releases == 1u);
    /* Phase 601 reclaims all three empty intermediate page-table frames. */
    assert(nusantara_os_pmm_free_frames(&machine.pmm) == free_before);

    /* Keep a sibling leaf mapped so the shared PT remains allocated while
     * the following conflict/rollback cases inspect it. */
    assert(nus_x86_64_pt_map_mmio_page(&pt_ops, root, va + 0x3000u,
        UINT64_C(0xFEBF3000), 36u) == NUS_X86_64_PT_OK);

    /* A conflicting second leaf must not be cleared by rollback of page one. */
    leaf = leaf_table(&machine, root, va);
    leaf[((va + 4096u) >> 12) & 511u] =
        UINT64_C(0x180000) | NUS_X86_64_PTE_PRESENT |
        NUS_X86_64_PTE_WRITABLE | NUS_X86_64_PTE_NO_EXECUTE |
        NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_PWT;
    assert(nus_pci_mmio_mapping_create(&mapping_ops, &physical, &mapping) == -3);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert((leaf[(va >> 12) & 511u] & NUS_X86_64_PTE_PRESENT) == 0u);
    assert((leaf[((va + 4096u) >> 12) & 511u] &
        NUS_X86_64_PTE_ADDRESS_MASK) == UINT64_C(0x180000));

    /* Force the first page's rollback unmap to fail after page two cannot
     * be mapped. The transaction must retain its VA and allow a safe retry. */
    leaf[((va + 4096u) >> 12) & 511u] = 0u;
    machine.fail_resolve_on_invalidation = machine.invalidations + 1u;
    assert(nus_pci_mmio_mapping_create(&mapping_ops, &physical, &mapping) == -4);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED);
    assert(machine.releases == 2u);
    machine.fail_resolve = 0;
    assert(nus_pci_mmio_mapping_destroy(&mapping) == 0);
    assert(mapping.state == NUS_PCI_MMIO_MAPPING_EMPTY);
    assert(machine.releases == 3u);
    leaf = leaf_table(&machine, root, va);
    assert((leaf[(va >> 12) & 511u] & NUS_X86_64_PTE_PRESENT) == 0u);
    assert(nus_x86_64_pt_unmap_mmio_page(&pt_ops, root, va + 0x3000u,
        UINT64_C(0xFEBF3000), 36u) == NUS_X86_64_PT_OK);

    puts("[LULUS] Phase 592 x86_64 PMM-backed PCI MMIO range map/unmap/rollback");
    return 0;
}
