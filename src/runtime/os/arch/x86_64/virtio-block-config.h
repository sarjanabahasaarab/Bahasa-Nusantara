#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_CONFIG_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_CONFIG_H

#include <stdint.h>
#include "virtio-block-capacity.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_BLK_COMMON_CONFIG_GENERATION_OFFSET 21u
#define NUS_VIRTIO_BLK_DEVICE_CAPACITY_OFFSET 0u
#define NUS_VIRTIO_BLK_DEVICE_CAPACITY_WIDTH 8u

/*
 * Platform callbacks access already-mapped VirtIO PCI capability regions.
 * read_common/read_device must perform volatile, width-correct MMIO reads
 * and convert little-endian register values to host integers.
 */
typedef int (*nus_virtio_blk_config_read_fn)(
    void *context, uint32_t offset, uint8_t width, uint64_t *value);

typedef struct nus_virtio_blk_config_io {
    uint32_t common_length;
    uint32_t device_length;
    nus_virtio_blk_config_read_fn read_common;
    nus_virtio_blk_config_read_fn read_device;
    void *context;
} nus_virtio_blk_config_io;

/* Read one-byte common_cfg.config_generation from offset 21. */
int nus_virtio_blk_config_read_generation(void *context,
                                           uint8_t *generation);

/* Read the 64-bit device_cfg.capacity field in 512-byte sectors. */
int nus_virtio_blk_config_read_capacity(void *context, uint64_t *sectors);

/* Read a stable capacity snapshot using the bounded generation retry API. */
int nus_virtio_blk_config_get_capacity(const nus_virtio_blk_config_io *io,
                                        nus_virtio_blk_capacity *capacity);

#ifdef __cplusplus
}
#endif
#endif
