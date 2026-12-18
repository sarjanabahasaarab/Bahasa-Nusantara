#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_CAPACITY_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_CAPACITY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_VIRTIO_BLK_CAPACITY_SECTOR_SIZE 512u
#define NUS_VIRTIO_BLK_CONFIG_RETRIES 8u

typedef struct nus_virtio_blk_capacity {
    uint64_t sectors;
    uint64_t bytes;
} nus_virtio_blk_capacity;

/*
 * Accessors must read common_cfg.config_generation and the 64-bit capacity
 * field from the mapped VirtIO Block device-specific configuration. Capacity
 * is always expressed in 512-byte sectors.
 */
typedef int (*nus_virtio_blk_read_generation_fn)(void *context,
                                                  uint8_t *generation);
typedef int (*nus_virtio_blk_read_capacity_fn)(void *context,
                                                uint64_t *sectors);

/*
 * Obtain a stable capacity snapshot. Retries boundedly when config_generation
 * changes during the read. Outputs are zeroed on every failure.
 * Returns 0 on success; negative values identify invalid input, accessor
 * failure, invalid capacity, or a continuously changing configuration.
 */
int nus_virtio_blk_get_capacity(
    nus_virtio_blk_read_generation_fn read_generation,
    nus_virtio_blk_read_capacity_fn read_capacity,
    void *context,
    nus_virtio_blk_capacity *capacity);

#ifdef __cplusplus
}
#endif
#endif
