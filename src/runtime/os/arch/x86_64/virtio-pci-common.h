#ifndef NUSANTARA_X86_64_VIRTIO_PCI_COMMON_H
#define NUSANTARA_X86_64_VIRTIO_PCI_COMMON_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_PCI_COMMON_MIN_LENGTH 56u

typedef int (*nus_virtio_pci_cfg_read_fn)(void *context, uint32_t offset,
                                          uint8_t width, uint64_t *value);
typedef int (*nus_virtio_pci_cfg_write_fn)(void *context, uint32_t offset,
                                           uint8_t width, uint64_t value);

typedef struct nus_virtio_pci_common_io {
    uint32_t length;
    nus_virtio_pci_cfg_read_fn read;
    nus_virtio_pci_cfg_write_fn write;
    void *context;
} nus_virtio_pci_common_io;

typedef struct nus_virtio_pci_queue_config {
    uint16_t queue_index;
    uint16_t queue_size;
    uint64_t descriptor_address;
    uint64_t available_address;
    uint64_t used_address;
    uint16_t notify_offset;
} nus_virtio_pci_queue_config;

/*
 * Configure one modern VirtIO PCI split queue using the standard common
 * configuration capability layout. Addresses must already refer to valid,
 * device-visible DMA ring memory. This does not map DMA or notify the device.
 */
int nus_virtio_pci_configure_queue(const nus_virtio_pci_common_io *common,
                                   uint16_t queue_index,
                                   uint16_t requested_size,
                                   uint64_t descriptor_address,
                                   uint64_t available_address,
                                   uint64_t used_address,
                                   nus_virtio_pci_queue_config *result);

#ifdef __cplusplus
}
#endif
#endif
