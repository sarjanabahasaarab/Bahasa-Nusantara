#ifndef NUSANTARA_X86_64_VIRTIO_X86_64_MMIO_H
#define NUSANTARA_X86_64_VIRTIO_X86_64_MMIO_H

#include "virtio-pci-notify-region.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Native x86_64 implementations for the Phase 538 platform callbacks.
 *
 * PRECONDITIONS:
 * - mapped_base must refer to a live PCI MMIO mapping, not ordinary RAM;
 * - the mapping must use an appropriate uncached/device memory type;
 * - the caller must have completed PCI resource discovery and BAR mapping;
 * - the mapping must remain valid for the duration of the operation.
 *
 * These functions do not map BARs, configure PAT/MTRRs, enable PCI memory
 * decoding/bus mastering, or provide DMA cache/IOMMU management.
 */
int nus_virtio_x86_64_mmio_write16(
    void *context, volatile uint8_t *mapped_base,
    uint32_t offset, uint16_t value);
int nus_virtio_x86_64_mmio_write_barrier(void *context);

#ifdef __cplusplus
}
#endif
#endif
