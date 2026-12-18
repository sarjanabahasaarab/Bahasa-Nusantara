/* SPDX-License-Identifier: Apache-2.0 */
#include "pci-mmio-x86-page-table.h"

static int valid_va_range(uint64_t va, uint64_t size)
{
    return size != 0u &&
        (va & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) == 0u &&
        (size & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) == 0u &&
        size - 1u <= UINT64_MAX - va;
}

static int valid_range(uint64_t va, uint64_t pa, uint64_t size)
{
    return valid_va_range(va, size) &&
        (pa & (NUS_PCI_MMIO_PAGE_SIZE - 1u)) == 0u &&
        size - 1u <= UINT64_MAX - pa;
}

static int reserve_va(void *context, uint64_t size, uint64_t alignment,
                      uint64_t *virtual_base)
{
    nus_pci_mmio_x86_page_table_backend *b =
        (nus_pci_mmio_x86_page_table_backend *)context;
    if (b == 0 || b->reserve == 0 || alignment != NUS_PCI_MMIO_PAGE_SIZE)
        return -1;
    return b->reserve(b->virtual_context, size, alignment, virtual_base);
}

static int release_va(void *context, uint64_t virtual_base, uint64_t size)
{
    nus_pci_mmio_x86_page_table_backend *b =
        (nus_pci_mmio_x86_page_table_backend *)context;
    if (b == 0 || b->release == 0) return -1;
    return b->release(b->virtual_context, virtual_base, size);
}

static int map_range(void *context, uint64_t va, uint64_t pa,
                     uint64_t size, uint8_t cache_policy)
{
    nus_pci_mmio_x86_page_table_backend *b =
        (nus_pci_mmio_x86_page_table_backend *)context;
    uint64_t offset;
    if (b == 0 || cache_policy != NUS_PCI_MMIO_CACHE_DEVICE ||
        !valid_range(va, pa, size)) return -1;

    for (offset = 0u; offset < size; offset += NUS_PCI_MMIO_PAGE_SIZE) {
        if (nus_x86_64_pt_map_mmio_page(&b->page_table, b->pml4_physical,
                va + offset, pa + offset, b->physical_address_bits) !=
            NUS_X86_64_PT_OK) {
            uint64_t rollback = offset;
            while (rollback != 0u) {
                rollback -= NUS_PCI_MMIO_PAGE_SIZE;
                (void)nus_x86_64_pt_unmap_mmio_page(&b->page_table,
                    b->pml4_physical, va + rollback, pa + rollback,
                    b->physical_address_bits);
            }
            return -1;
        }
    }
    return 0;
}

/* Idempotent: absent pages are already clean; any present non-MMIO leaf or
 * backend/TLB failure keeps the whole VA reservation alive for retry. */
static int unmap_range(void *context, uint64_t va, uint64_t size)
{
    nus_pci_mmio_x86_page_table_backend *b =
        (nus_pci_mmio_x86_page_table_backend *)context;
    uint64_t offset;
    int failed = 0;
    if (b == 0 || !valid_va_range(va, size)) return -1;

    for (offset = 0u; offset < size; offset += NUS_PCI_MMIO_PAGE_SIZE) {
        int status = nus_x86_64_pt_unmap_mmio_page_at(&b->page_table,
            b->pml4_physical, va + offset, b->physical_address_bits);
        if (status != NUS_X86_64_PT_OK &&
            status != NUS_X86_64_PT_NOT_MAPPED)
            failed = 1;
    }
    return failed ? -1 : 0;
}

int nus_pci_mmio_x86_page_table_ops_init(
    nus_pci_mmio_x86_page_table_backend *backend,
    const nus_x86_64_page_table_ops *page_table,
    uint64_t pml4_physical, uint8_t physical_address_bits,
    void *virtual_context,
    int (*reserve)(void *, uint64_t, uint64_t, uint64_t *),
    int (*release)(void *, uint64_t, uint64_t),
    nus_pci_mmio_mapping_ops *mapping_ops)
{
    if (backend == 0 || page_table == 0 || page_table->table_pointer == 0 ||
        page_table->allocate_table == 0 || page_table->release_table == 0 ||
        page_table->invalidate_page == 0 || pml4_physical == 0u ||
        physical_address_bits < 12u || physical_address_bits > 52u ||
        reserve == 0 || release == 0 || mapping_ops == 0)
        return -1;
    backend->page_table = *page_table;
    backend->pml4_physical = pml4_physical;
    backend->physical_address_bits = physical_address_bits;
    backend->virtual_context = virtual_context;
    backend->reserve = reserve;
    backend->release = release;
    mapping_ops->context = backend;
    mapping_ops->reserve = reserve_va;
    mapping_ops->map = map_range;
    mapping_ops->unmap = unmap_range;
    mapping_ops->release = release_va;
    return 0;
}
