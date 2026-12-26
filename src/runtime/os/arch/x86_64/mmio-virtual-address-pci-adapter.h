/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_MMIO_VA_PCI_ADAPTER_H
#define NUSANTARA_X86_64_MMIO_VA_PCI_ADAPTER_H

#include <stdatomic.h>
#include <stdint.h>
#include "mmio-virtual-address.h"
#include "pci-mmio-map.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_MMIO_VA_PCI_ADAPTER_MAGIC UINT32_C(0x4E565041)

typedef int (*nus_mmio_va_pci_map_fn)(
    void *context, uint64_t virtual_base, uint64_t physical_base,
    uint64_t size, uint8_t cache_policy);
typedef int (*nus_mmio_va_pci_unmap_fn)(
    void *context, uint64_t virtual_base, uint64_t size);

/*
 * Bridges the generation-safe MMIO VA manager to the PCI MMIO transaction
 * contract. The page-table map/unmap callbacks remain platform-owned.
 *
 * Caller must zero-initialize adapter storage. The manager must outlive the
 * adapter and every mapping created through it. Do not destroy the adapter
 * while any mapping is active or requires recovery.
 */
typedef struct nus_mmio_va_pci_adapter {
    uint32_t magic;
    nus_mmio_va_manager *manager;
    void *page_table_context;
    nus_mmio_va_pci_map_fn map;
    nus_mmio_va_pci_unmap_fn unmap;
    atomic_flag lock;
    nus_mmio_va_handle handles[NUS_MMIO_VA_MAX_RESERVATIONS];
    uint8_t active[NUS_MMIO_VA_MAX_RESERVATIONS];
} nus_mmio_va_pci_adapter;

int nus_mmio_va_pci_adapter_init(
    nus_mmio_va_pci_adapter *adapter,
    nus_mmio_va_manager *manager,
    void *page_table_context,
    nus_mmio_va_pci_map_fn map,
    nus_mmio_va_pci_unmap_fn unmap);

/* Produces ownership-token mapping ops; legacy reserve/release stay null. */
int nus_mmio_va_pci_adapter_mapping_ops_init(
    nus_mmio_va_pci_adapter *adapter,
    nus_pci_mmio_mapping_ops *mapping_ops);

#ifdef __cplusplus
}
#endif
#endif
