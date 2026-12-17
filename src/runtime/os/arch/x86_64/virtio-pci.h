#ifndef NUSANTARA_X86_64_VIRTIO_PCI_H
#define NUSANTARA_X86_64_VIRTIO_PCI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_PCI_VENDOR_ID 0x1AF4u
#define NUS_VIRTIO_PCI_CAP_VENDOR 0x09u
#define NUS_VIRTIO_PCI_CAP_COMMON 1u
#define NUS_VIRTIO_PCI_CAP_NOTIFY 2u
#define NUS_VIRTIO_PCI_CAP_ISR 3u
#define NUS_VIRTIO_PCI_CAP_DEVICE 4u
#define NUS_VIRTIO_PCI_CAP_PCI_CFG 5u
#define NUS_VIRTIO_PCI_MAX_CAPABILITIES 5u

typedef int (*nus_virtio_pci_read32_fn)(void *context, uint16_t offset, uint32_t *value);

typedef struct nus_virtio_pci_capability {
    uint8_t cfg_type;
    uint8_t bar;
    uint32_t offset;
    uint32_t length;
    uint32_t notify_multiplier;
    uint8_t has_notify_multiplier;
} nus_virtio_pci_capability;

typedef struct nus_virtio_pci_capability_set {
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t count;
    nus_virtio_pci_capability entries[NUS_VIRTIO_PCI_MAX_CAPABILITIES];
} nus_virtio_pci_capability_set;

/*
 * Parse the standard PCI capability list and VirtIO vendor capabilities.
 * This routine performs config-space reads only: it never maps BARs, enables
 * bus mastering, allocates DMA, or performs device I/O.
 */
int nus_virtio_pci_parse_capabilities(nus_virtio_pci_read32_fn read32,
                                      void *context,
                                      uint16_t vendor_id,
                                      uint16_t device_id,
                                      uint8_t capabilities_pointer,
                                      nus_virtio_pci_capability_set *result);

#ifdef __cplusplus
}
#endif
#endif
