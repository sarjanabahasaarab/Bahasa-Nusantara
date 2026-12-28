#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_BRINGUP_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_PCI_BRINGUP_H
#include <stdint.h>
#include "virtio-block-pci-decode.h"
#include "virtio-pci-startup.h"

typedef enum {
    NUS_VIRTIO_BLK_BRINGUP_OK = 0,
    NUS_VIRTIO_BLK_BRINGUP_INVALID = -1,
    NUS_VIRTIO_BLK_BRINGUP_DECODE = -2,
    NUS_VIRTIO_BLK_BRINGUP_NEGOTIATION = -3
} nus_virtio_blk_bringup_result;

typedef struct {
    nus_virtio_pci_decode_result decode_status;
    int negotiation_status;
    nus_virtio_pci_startup_result startup;
} nus_virtio_blk_bringup_report;

/* Ordered, serialized software bring-up for an already discovered and bound
 * modern VirtIO Block PCI function:
 *   verify PCI identity + persistent MMIO bindings -> enable Memory Space ->
 *   reset/ACKNOWLEDGE/DRIVER -> negotiate supported feature bits.
 *
 * This routine does NOT enable PCI Bus Master, allocate DMA, configure queues,
 * set DRIVER_OK, install interrupts, or issue block I/O. Device must be fully
 * quiesced before reset. Caller owns PCI transport, binding and report.
 * A failure after Memory Space enable leaves it enabled; caller must keep the
 * device quiesced and perform explicit recovery rather than freeing mappings. */
nus_virtio_blk_bringup_result nus_virtio_blk_pci_bringup(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_virtio_blk_pci_mmio_owner *owner,
    const nus_virtio_blk_pci_binding *binding,
    uint8_t device_quiesced, uint32_t reset_poll_limit,
    uint64_t driver_features, uint64_t required_features,
    nus_virtio_blk_bringup_report *report);
#endif
