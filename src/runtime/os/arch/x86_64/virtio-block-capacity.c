#include "virtio-block-capacity.h"

#include <stdint.h>

int nus_virtio_blk_get_capacity(
    nus_virtio_blk_read_generation_fn read_generation,
    nus_virtio_blk_read_capacity_fn read_capacity,
    void *context,
    nus_virtio_blk_capacity *capacity) {
    uint8_t before = 0u;
    uint8_t after = 0u;
    uint64_t sectors = 0u;
    uint32_t attempt;

    if (capacity == 0) return -1;
    capacity->sectors = 0u;
    capacity->bytes = 0u;
    if (read_generation == 0 || read_capacity == 0) return -2;

    for (attempt = 0u; attempt < NUS_VIRTIO_BLK_CONFIG_RETRIES; ++attempt) {
        if (read_generation(context, &before) != 0) return -3;
        if (read_capacity(context, &sectors) != 0) return -4;
        if (read_generation(context, &after) != 0) return -5;
        if (before != after) continue;
        if (sectors == 0u ||
            sectors > UINT64_MAX / NUS_VIRTIO_BLK_CAPACITY_SECTOR_SIZE)
            return -6;
        capacity->sectors = sectors;
        capacity->bytes =
            sectors * NUS_VIRTIO_BLK_CAPACITY_SECTOR_SIZE;
        return 0;
    }
    return -7;
}
