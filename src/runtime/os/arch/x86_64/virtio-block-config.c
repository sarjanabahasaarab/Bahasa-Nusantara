#include "virtio-block-config.h"

#include <stdint.h>

static int valid_region_read(uint32_t length, uint32_t offset, uint8_t width) {
    if (width != 1u && width != 2u && width != 4u && width != 8u)
        return 0;
    if ((offset & (uint32_t)(width - 1u)) != 0u) return 0;
    if (offset > length || (uint32_t)width > length - offset) return 0;
    return 1;
}

int nus_virtio_blk_config_read_generation(void *context,
                                           uint8_t *generation) {
    nus_virtio_blk_config_io *io = (nus_virtio_blk_config_io *)context;
    uint64_t value = 0u;

    if (io == 0 || generation == 0 || io->read_common == 0) return -1;
    if (!valid_region_read(io->common_length,
            NUS_VIRTIO_BLK_COMMON_CONFIG_GENERATION_OFFSET, 1u)) return -2;
    if (io->read_common(io->context,
            NUS_VIRTIO_BLK_COMMON_CONFIG_GENERATION_OFFSET,
            1u, &value) != 0) return -3;
    if (value > UINT8_MAX) return -4;
    *generation = (uint8_t)value;
    return 0;
}

int nus_virtio_blk_config_read_capacity(void *context, uint64_t *sectors) {
    nus_virtio_blk_config_io *io = (nus_virtio_blk_config_io *)context;
    uint64_t value = 0u;

    if (io == 0 || sectors == 0 || io->read_device == 0) return -1;
    if (!valid_region_read(io->device_length,
            NUS_VIRTIO_BLK_DEVICE_CAPACITY_OFFSET,
            NUS_VIRTIO_BLK_DEVICE_CAPACITY_WIDTH)) return -2;
    if (io->read_device(io->context,
            NUS_VIRTIO_BLK_DEVICE_CAPACITY_OFFSET,
            NUS_VIRTIO_BLK_DEVICE_CAPACITY_WIDTH, &value) != 0) return -3;
    *sectors = value;
    return 0;
}

int nus_virtio_blk_config_get_capacity(const nus_virtio_blk_config_io *io,
                                        nus_virtio_blk_capacity *capacity) {
    if (capacity == 0) return -1;
    capacity->sectors = 0u;
    capacity->bytes = 0u;
    if (io == 0) return -2;
    if (io->common_length < 22u || io->device_length < 8u ||
        io->read_common == 0 || io->read_device == 0) return -3;
    return nus_virtio_blk_get_capacity(
        nus_virtio_blk_config_read_generation,
        nus_virtio_blk_config_read_capacity,
        (void *)io, capacity);
}
