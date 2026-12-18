#ifndef NUSANTARA_X86_64_VIRTIO_PCI_MAPPED_COMMON_H
#define NUSANTARA_X86_64_VIRTIO_PCI_MAPPED_COMMON_H

#include "virtio-mmio-map.h"
#include "virtio-pci-common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Bind an already mapped modern VirtIO PCI common_cfg region to the common
 * configuration API. Accesses are native-width volatile MMIO operations on
 * little-endian x86_64. The caller must ensure the mapping has suitable
 * device memory attributes and that access is serialized per device.
 */
int nus_virtio_pci_common_bind_mapped(
    const nus_virtio_mmio_region *region,
    nus_virtio_pci_common_io *common);

#ifdef __cplusplus
}
#endif
#endif
