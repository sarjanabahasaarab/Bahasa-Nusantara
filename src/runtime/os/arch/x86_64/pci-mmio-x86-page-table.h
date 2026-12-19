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
    int (*reserve)(void *, uint64_t, uint64_t, uint64_t *);
    int (*release)(void *, uint64_t, uint64_t);
    /* Tracks only the prefix of pages successfully installed by this
     * backend; it prevents rollback from touching a conflicting foreign PTE. */
    uint64_t mapped_virtual_base;
    uint64_t mapped_physical_base;
    uint64_t mapped_size;
    uint64_t mapped_bytes;
} nus_pci_mmio_x86_page_table_backend;
/* unmap callback is idempotent for pages already removed. Caller serializes. */
int nus_pci_mmio_x86_page_table_ops_init(
    nus_pci_mmio_x86_page_table_backend *,
    const nus_x86_64_page_table_ops *, uint64_t, uint8_t, void *,
    int (*)(void *, uint64_t, uint64_t, uint64_t *),
    int (*)(void *, uint64_t, uint64_t), nus_pci_mmio_mapping_ops *);
#ifdef __cplusplus
}
#endif
#endif
