#include "virtio-block-mapped-config.h"

#include <stdint.h>

static int read_le_volatile(const nus_virtio_mmio_region *region,
                            uint32_t offset, uint8_t width,
                            uint64_t *value) {
    uint64_t result = 0u;
    uint8_t i;
    if (region == 0 || value == 0 || region->virtual_address == 0) return -1;
    if (width != 1u && width != 2u && width != 4u && width != 8u) return -2;
    if ((offset & (uint32_t)(width - 1u)) != 0u) return -3;
    if (offset > region->length || (uint32_t)width > region->length - offset)
        return -4;
    for (i = 0u; i < width; ++i)
        result |= ((uint64_t)region->virtual_address[offset + i]) << (8u * i);
    *value = result;
    return 0;
}

static int read_common(void *context, uint32_t offset, uint8_t width,
                       uint64_t *value) {
    const nus_virtio_blk_mapped_config *mapped =
        (const nus_virtio_blk_mapped_config *)context;
    if (mapped == 0) return -1;
    return read_le_volatile(mapped->common, offset, width, value);
}

static int read_device(void *context, uint32_t offset, uint8_t width,
                       uint64_t *value) {
    const nus_virtio_blk_mapped_config *mapped =
        (const nus_virtio_blk_mapped_config *)context;
    if (mapped == 0) return -1;
    return read_le_volatile(mapped->device, offset, width, value);
}

int nus_virtio_blk_config_bind_mapped_regions(
    const nus_virtio_mmio_region *common,
    const nus_virtio_mmio_region *device,
    nus_virtio_blk_mapped_config *mapped,
    nus_virtio_blk_config_io *io) {
    if (common == 0 || device == 0 || mapped == 0 || io == 0) return -1;
    if (common->virtual_address == 0 || device->virtual_address == 0)
        return -2;
    if (common->length < 22u || device->length < 8u) return -3;

    mapped->common = common;
    mapped->device = device;
    io->common_length = common->length;
    io->device_length = device->length;
    io->read_common = read_common;
    io->read_device = read_device;
    io->context = mapped;
    return 0;
}
