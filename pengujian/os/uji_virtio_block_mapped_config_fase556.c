#include "../../src/runtime/os/arch/x86_64/virtio-block-mapped-config.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    volatile uint8_t common_bytes[56];
    volatile uint8_t device_bytes[8];
    nus_virtio_mmio_region common = { 0x1000u, 56u, common_bytes };
    nus_virtio_mmio_region device = { 0x2000u, 8u, device_bytes };
    nus_virtio_blk_mapped_config mapped;
    nus_virtio_blk_config_io io;
    nus_virtio_blk_capacity capacity;
    uint64_t sectors = 0u;
    uint8_t generation = 0u;

    memset((void *)common_bytes, 0, sizeof(common_bytes));
    memset((void *)device_bytes, 0, sizeof(device_bytes));
    common_bytes[21] = 0x2Au;
    device_bytes[0] = 0x00u;
    device_bytes[1] = 0x10u;
    device_bytes[2] = 0x00u;
    device_bytes[3] = 0x00u;
    device_bytes[4] = 0x00u;
    device_bytes[5] = 0x00u;
    device_bytes[6] = 0x00u;
    device_bytes[7] = 0x00u;

    assert(nus_virtio_blk_config_bind_mapped_regions(
        &common, &device, &mapped, &io) == 0);
    assert(nus_virtio_blk_config_read_generation(&io, &generation) == 0);
    assert(generation == 0x2Au);
    assert(nus_virtio_blk_config_read_capacity(&io, &sectors) == 0);
    assert(sectors == 4096u);
    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == 0);
    assert(capacity.sectors == 4096u);
    assert(capacity.bytes == 2097152u);

    common.length = 21u;
    assert(nus_virtio_blk_config_bind_mapped_regions(
        &common, &device, &mapped, &io) == -3);
    common.length = 56u;
    device.length = 7u;
    assert(nus_virtio_blk_config_bind_mapped_regions(
        &common, &device, &mapped, &io) == -3);
    device.length = 8u;
    device.virtual_address = 0;
    assert(nus_virtio_blk_config_bind_mapped_regions(
        &common, &device, &mapped, &io) == -2);
    assert(nus_virtio_blk_config_bind_mapped_regions(
        0, &device, &mapped, &io) == -1);

    puts("Phase 556 mapped VirtIO Block config: PASS");
    return 0;
}
