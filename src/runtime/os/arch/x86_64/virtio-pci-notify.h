#ifndef NUSANTARA_X86_64_VIRTIO_PCI_NOTIFY_H
#define NUSANTARA_X86_64_VIRTIO_PCI_NOTIFY_H

#include <stdint.h>
#include "virtio-pci-common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*nus_virtio_notify_write_fn)(void *context, uint32_t offset,
                                          uint8_t width, uint64_t value);
typedef int (*nus_virtio_notify_barrier_fn)(void *context);

typedef struct nus_virtio_notify_io {
    uint32_t length;
    uint32_t offset_multiplier;
    nus_virtio_notify_write_fn write;
    nus_virtio_notify_barrier_fn write_barrier;
    void *context;
} nus_virtio_notify_io;

/*
 * Ring a modern VirtIO PCI notification doorbell for a configured queue.
 * The caller must supply the already mapped notify capability and multiplier
 * from the parsed PCI capability. The write callback must perform a real,
 * correctly ordered MMIO write on the target platform.
 */
int nus_virtio_pci_notify_queue(const nus_virtio_notify_io *notify,
                                const nus_virtio_pci_queue_config *queue);

#ifdef __cplusplus
}
#endif
#endif
