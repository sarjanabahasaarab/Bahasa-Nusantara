#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_DISCOVERY_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_DISCOVERY_H

#include <stdint.h>
#include "pci-config.h"
#include "virtio-pci.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_BLK_PCI_DEVICE_ID 0x1042u

typedef struct nus_virtio_blk_pci_candidate {
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    uint8_t header_type;
    nus_virtio_pci_capability_set capabilities;
} nus_virtio_blk_pci_candidate;

/*
 * Read-only enumeration of modern VirtIO Block PCI functions.
 * Scans the caller-selected bus interval, respects multifunction headers,
 * and parses each matching function's modern vendor capabilities.
 *
 * No BAR is probed or changed; PCI command bits, MMIO mappings, DMA, queues,
 * interrupts and disk I/O are untouched. The caller owns the candidate array.
 *
 * Returns 0 on a complete scan, -1 for invalid arguments/config-space I/O,
 * -2 if candidate capacity was insufficient (count_out reports total matches),
 * or -3 if the scan encountered malformed VirtIO capability lists
 * (valid candidates remain available and malformed_out reports the count).
 */
int nus_virtio_blk_pci_discover_ex(
    nus_pci_cf8cfc *pci,
    nus_virtio_blk_pci_candidate *candidates,
    uint16_t candidate_capacity,
    uint16_t *count_out,
    uint16_t *malformed_out,
    int *parse_error_out);

/* Compatibility wrapper without parser diagnostics. */
int nus_virtio_blk_pci_discover(
    nus_pci_cf8cfc *pci,
    nus_virtio_blk_pci_candidate *candidates,
    uint16_t candidate_capacity,
    uint16_t *count_out,
    uint16_t *malformed_out);

#ifdef __cplusplus
}
#endif
#endif
