#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_MAPPED_CONFIG_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_MAPPED_CONFIG_H

#include "virtio-block-config.h"
#include "virtio-mmio-map.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_virtio_blk_mapped_config {
    const nus_virtio_mmio_region *common;
    const nus_virtio_mmio_region *device;
} nus_virtio_blk_mapped_config;

/*
 * Bind already-mapped common_cfg and device_cfg capability regions to the
 * Phase 555 capacity reader. Reads use volatile byte accesses and assemble
 * little-endian register values. Mapping, PCI command setup, and device
 * discovery remain the platform's responsibility.
 */
int nus_virtio_blk_config_bind_mapped_regions(
    const nus_virtio_mmio_region *common,
    const nus_virtio_mmio_region *device,
    nus_virtio_blk_mapped_config *mapped,
    nus_virtio_blk_config_io *io);

#ifdef __cplusplus
}
#endif
#endif
