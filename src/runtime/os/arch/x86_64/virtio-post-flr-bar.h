#ifndef NUSANTARA_X86_64_VIRTIO_POST_FLR_BAR_H
#define NUSANTARA_X86_64_VIRTIO_POST_FLR_BAR_H

#include "pci-config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Read-only resource evidence. This does not map the BAR or enable decoding. */
typedef struct nus_pci_post_flr_memory_bar {
    nus_pci_post_flr_snapshot device;
    nus_pci_bar_info bar;
    uint8_t bar_index;
} nus_pci_post_flr_memory_bar;

/* Verify device identity and read one firmware-programmed memory BAR.
 * Rejects I/O BARs and unassigned BARs. No BAR sizing writes, mapping,
 * memory-space enable, Bus Master enable, DMA, or device I/O are performed.
 * Returns -1 for invalid arguments/device verification failure,
 * -2 for BAR read/decode failure, -3 for an I/O BAR, or -4 if unassigned.
 * This is read-only evidence, not proof that the address is mapped or safe
 * to dereference. PCI hot-plug serialization remains the caller's duty. */
int nus_pci_cf8cfc_verify_post_flr_memory_bar(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    uint16_t expected_vendor_id, uint16_t expected_device_id,
    uint8_t bar_index, nus_pci_post_flr_memory_bar *result);

#ifdef __cplusplus
}
#endif
#endif
