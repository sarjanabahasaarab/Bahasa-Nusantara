#ifndef NUSANTARA_X86_64_PCI_MMIO_MAP_H
#define NUSANTARA_X86_64_PCI_MMIO_MAP_H

#include "pci-mmio-range.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_PCI_MMIO_PAGE_SIZE UINT64_C(4096)
#define NUS_PCI_MMIO_CACHE_DEVICE 1u

typedef enum nus_pci_mmio_mapping_state {
    NUS_PCI_MMIO_MAPPING_EMPTY = 0,
    NUS_PCI_MMIO_MAPPING_RESERVED = 1,
    NUS_PCI_MMIO_MAPPING_ACTIVE = 2
} nus_pci_mmio_mapping_state;

/* Platform backend must implement real VA reservation and page-table
 * operations with device memory attributes and required TLB synchronization.
 * Callbacks return 0 on success. */
typedef struct nus_pci_mmio_mapping_ops {
    void *context;
    int (*reserve)(void *context, uint64_t size, uint64_t alignment,
                   uint64_t *virtual_base);
    int (*map)(void *context, uint64_t virtual_base, uint64_t physical_base,
               uint64_t size, uint8_t cache_policy);
    int (*unmap)(void *context, uint64_t virtual_base, uint64_t size);
    int (*release)(void *context, uint64_t virtual_base, uint64_t size);
} nus_pci_mmio_mapping_ops;

typedef struct nus_pci_mmio_mapping {
    nus_pci_mmio_mapping_ops ops;
    nus_pci_mmio_range physical;
    uint64_t virtual_base;
    nus_pci_mmio_mapping_state state;
} nus_pci_mmio_mapping;

/* Map a previously validated range transactionally.
 * Returns 0 active, -1 invalid input/range, -2 VA reservation failed,
 * -3 map failed and reservation rollback succeeded, -4 map failed but
 * reservation rollback failed (state remains RESERVED). */
int nus_pci_mmio_mapping_create(
    const nus_pci_mmio_mapping_ops *ops,
    const nus_pci_mmio_range *physical,
    nus_pci_mmio_mapping *mapping);

/* Idempotently tear down an ACTIVE or RESERVED mapping. If unmap fails,
 * reservation is retained. If release fails, state remains RESERVED so
 * the caller can retry. Returns 0 empty, -1 invalid state/arguments,
 * -2 unmap failed, -3 release failed. */
int nus_pci_mmio_mapping_destroy(nus_pci_mmio_mapping *mapping);

#ifdef __cplusplus
}
#endif
#endif
