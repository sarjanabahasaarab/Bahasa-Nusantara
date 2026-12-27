/* SPDX-License-Identifier: Apache-2.0 */
#include "pci-mmio-x86-page-table.h"

static int valid_va_range(uint64_t va, uint64_t size)
{
    return size != 0u && (va & 4095u) == 0u && (size & 4095u) == 0u &&
        size - 1u <= UINT64_MAX - va;
}
static int valid_range(uint64_t va, uint64_t pa, uint64_t size)
{
    return valid_va_range(va, size) && (pa & 4095u) == 0u &&
        size - 1u <= UINT64_MAX - pa;
}
static int reserve_va(void *context, uint64_t size, uint64_t alignment,
                      uint64_t *virtual_base)
{
    nus_pci_mmio_x86_page_table_backend *b = context;
    if (b == 0 || b->reserve == 0 || alignment != 4096u) return -1;
    return b->reserve(b->virtual_context, size, alignment, virtual_base);
}
static int release_va(void *context, uint64_t va, uint64_t size)
{
    nus_pci_mmio_x86_page_table_backend *b = context;
    if (b == 0 || b->release == 0) return -1;
    return b->release(b->virtual_context, va, size);
}
static int map_range(void *context, uint64_t va, uint64_t pa,
                     uint64_t size, uint8_t cache_policy)
{
    nus_pci_mmio_x86_page_table_backend *b = context;
    uint64_t offset;
    if (b == 0 || cache_policy != NUS_PCI_MMIO_CACHE_DEVICE ||
        !valid_range(va, pa, size) || b->mapped_bytes != 0u) return -1;
    b->mapped_virtual_base = va;
    b->mapped_physical_base = pa;
    b->mapped_size = size;
    b->mapped_bytes = 0u;
    for (offset = 0u; offset < size; offset += 4096u) {
        if (nus_x86_64_pt_map_mmio_page(&b->page_table, b->pml4_physical,
                va + offset, pa + offset, b->physical_address_bits) !=
            NUS_X86_64_PT_OK) {
            uint64_t rollback = offset;
            int failed = 0;
            while (rollback != 0u) {
                int status;
                rollback -= 4096u;
                status = nus_x86_64_pt_unmap_mmio_page(&b->page_table,
                    b->pml4_physical, va + rollback, pa + rollback,
                    b->physical_address_bits);
                if (status != NUS_X86_64_PT_OK &&
                    status != NUS_X86_64_PT_NOT_MAPPED) failed = 1;
            }
            if (!failed) b->mapped_bytes = 0u;
            else b->mapped_bytes = offset;
            return -1;
        }
        b->mapped_bytes = offset + 4096u;
    }
    return 0;
}
/* Only pages successfully installed by this backend are touched. Already
 * absent pages are accepted, making retries safe after partial TLB/backend
 * failure. The reserved VA must remain held until this callback succeeds. */
static int unmap_range(void *context, uint64_t va, uint64_t size)
{
    nus_pci_mmio_x86_page_table_backend *b = context;
    uint64_t offset;
    int failed = 0;
    if (b == 0 || !valid_va_range(va, size) ||
        va != b->mapped_virtual_base || size != b->mapped_size) return -1;
    for (offset = 0u; offset < b->mapped_bytes; offset += 4096u) {
        int status = nus_x86_64_pt_unmap_mmio_page(&b->page_table,
            b->pml4_physical, va + offset, b->mapped_physical_base + offset,
            b->physical_address_bits);
        if (status != NUS_X86_64_PT_OK &&
            status != NUS_X86_64_PT_NOT_MAPPED) failed = 1;
    }
    if (failed) return -1;
    b->mapped_bytes = 0u;
    return 0;
}
int nus_pci_mmio_x86_page_table_ops_init(
    nus_pci_mmio_x86_page_table_backend *b,
    const nus_x86_64_page_table_ops *pt, uint64_t pml4, uint8_t bits,
    void *virtual_context,
    int (*reserve)(void *, uint64_t, uint64_t, uint64_t *),
    int (*release)(void *, uint64_t, uint64_t),
    nus_pci_mmio_mapping_ops *mapping_ops)
{
    if (b == 0 || pt == 0 || pt->table_pointer == 0 ||
        pt->allocate_table == 0 || pt->release_table == 0 ||
        (pt->invalidate_page == 0 && pt->invalidate_page_sync == 0) ||
        pml4 == 0u || bits < 12u || bits > 52u ||
        reserve == 0 || release == 0 || mapping_ops == 0) return -1;
    b->page_table = *pt;
    b->pml4_physical = pml4;
    b->physical_address_bits = bits;
    b->virtual_context = virtual_context;
    b->reserve = reserve;
    b->release = release;
    b->mapped_virtual_base = 0u;
    b->mapped_physical_base = 0u;
    b->mapped_size = 0u;
    b->mapped_bytes = 0u;
    mapping_ops->context = b;
    mapping_ops->reserve = reserve_va;
    mapping_ops->map = map_range;
    mapping_ops->unmap = unmap_range;
    mapping_ops->release = release_va;
    mapping_ops->reserve_owned = 0;
    mapping_ops->release_owned = 0;
    return 0;
}
