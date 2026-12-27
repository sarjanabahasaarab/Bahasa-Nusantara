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
    NUS_PCI_MMIO_MAPPING_ACTIVE = 2,
    NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED = 3
} nus_pci_mmio_mapping_state;
typedef struct nus_pci_mmio_mapping_ops {
    void *context;
    int (*reserve)(void *, uint64_t, uint64_t, uint64_t *);
    int (*map)(void *, uint64_t, uint64_t, uint64_t, uint8_t);
    /* Must be idempotent: absent pages count as already unmapped. */
    int (*unmap)(void *, uint64_t, uint64_t);
    int (*release)(void *, uint64_t, uint64_t);
    /*
     * Preferred ownership-aware API. The token must identify this exact
     * reservation generation; it prevents a stale mapping from releasing a
     * newer reservation that happens to reuse the same VA and size.
     * Provide both callbacks or neither. Legacy reserve/release remain
     * supported for backends that cannot issue ownership tokens.
     */
    int (*reserve_owned)(void *, uint64_t, uint64_t, uint64_t *, uint64_t *);
    int (*release_owned)(void *, uint64_t, uint64_t, uint64_t);
} nus_pci_mmio_mapping_ops;
typedef struct nus_pci_mmio_mapping {
    nus_pci_mmio_mapping_ops ops;
    nus_pci_mmio_range physical;
    uint64_t virtual_base;
    uint64_t reservation_token;
    nus_pci_mmio_mapping_state state;
} nus_pci_mmio_mapping;
/* Initialize only fresh storage or an EMPTY mapping; never reset an active mapping. */
void nus_pci_mmio_mapping_init(nus_pci_mmio_mapping *);
int nus_pci_mmio_mapping_create(const nus_pci_mmio_mapping_ops *,
    const nus_pci_mmio_range *, nus_pci_mmio_mapping *);
int nus_pci_mmio_mapping_destroy(nus_pci_mmio_mapping *);
#ifdef __cplusplus
}
#endif
#endif
