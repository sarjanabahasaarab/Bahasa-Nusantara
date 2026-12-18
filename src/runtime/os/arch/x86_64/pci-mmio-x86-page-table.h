/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_PCI_MMIO_X86_PAGE_TABLE_H
#define NUSANTARA_PCI_MMIO_X86_PAGE_TABLE_H

#include "pci-mmio-map.h"
#include "x86-page-table.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_pci_mmio_x86_page_table_backend {
    nus_x86_64_page_table_ops page_table;
    uint64_t pml4_physical;
    uint8_t physical_address_bits;
    void *virtual_context;
    int (*reserve)(void *context, uint64_t size, uint64_t alignment,
                   uint64_t *virtual_base);
    int (*release)(void *context, uint64_t virtual_base, uint64_t size);
} nus_pci_mmio_x86_page_table_backend;

/* Builds Phase 590 mapping callbacks around the Phase 591 page-table walker.
 * The unmap callback is idempotent for absent leaf pages, which is required
 * for safe rollback of partially completed ranges. Caller serializes use. */
int nus_pci_mmio_x86_page_table_ops_init(
    nus_pci_mmio_x86_page_table_backend *backend,
    const nus_x86_64_page_table_ops *page_table,
    uint64_t pml4_physical,
    uint8_t physical_address_bits,
    void *virtual_context,
    int (*reserve)(void *, uint64_t, uint64_t, uint64_t *),
    int (*release)(void *, uint64_t, uint64_t),
    nus_pci_mmio_mapping_ops *mapping_ops);

#ifdef __cplusplus
}
#endif
#endif
