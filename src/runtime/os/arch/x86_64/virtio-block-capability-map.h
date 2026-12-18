#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_CAPABILITY_MAP_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_CAPABILITY_MAP_H

#include "virtio-block-mapped-config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_virtio_blk_capability_regions {
    nus_virtio_mmio_region common;
    nus_virtio_mmio_region device;
} nus_virtio_blk_capability_regions;

/*
 * Find exactly one common_cfg and one device_cfg capability, map each
 * validated BAR subrange, then bind the resulting regions to the Phase 555
 * capacity reader. BAR resources and the mapping callback are supplied by
 * the platform; this function does not assign BARs, enable PCI decoding,
 * negotiate features, create DMA mappings, or issue disk I/O.
 */
int nus_virtio_blk_map_config_capabilities(
    const nus_virtio_pci_capability_set *capabilities,
    const nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT],
    nus_mmio_map_fn map_mmio,
    void *map_context,
    nus_virtio_blk_capability_regions *regions,
    nus_virtio_blk_mapped_config *mapped,
    nus_virtio_blk_config_io *io);

#ifdef __cplusplus
}
#endif
#endif
