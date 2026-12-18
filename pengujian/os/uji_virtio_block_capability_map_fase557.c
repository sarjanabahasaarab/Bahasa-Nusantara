#include "../../src/runtime/os/arch/x86_64/virtio-block-capability-map.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_mapper {
    volatile uint8_t common[56];
    volatile uint8_t device[8];
    uint32_t calls;
    uint8_t fail_device;
} fake_mapper;

static volatile uint8_t *map_region(void *opaque, uint64_t physical,
                                    uint32_t length) {
    fake_mapper *fake = (fake_mapper *)opaque;
    ++fake->calls;
    if (physical == 0x1010u && length == 56u) return fake->common;
    if (physical == 0x2040u && length == 8u && fake->fail_device == 0u)
        return fake->device;
    return NULL;
}

static void assert_outputs_cleared(
    const nus_virtio_blk_capability_regions *regions,
    const nus_virtio_blk_mapped_config *mapped,
    const nus_virtio_blk_config_io *io) {
    assert(regions->common.virtual_address == NULL);
    assert(regions->common.physical_address == 0u);
    assert(regions->common.length == 0u);
    assert(regions->device.virtual_address == NULL);
    assert(regions->device.physical_address == 0u);
    assert(regions->device.length == 0u);
    assert(mapped->common == NULL && mapped->device == NULL);
    assert(io->common_length == 0u && io->device_length == 0u);
    assert(io->read_common == NULL && io->read_device == NULL);
    assert(io->context == NULL);
}

int main(void) {
    fake_mapper fake;
    nus_virtio_pci_capability_set caps;
    nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT] = {{0u}};
    nus_virtio_blk_capability_regions regions;
    nus_virtio_blk_mapped_config mapped;
    nus_virtio_blk_config_io io;
    nus_virtio_blk_capacity capacity;
    uint64_t sectors = 0u;

    memset(&fake, 0, sizeof(fake));
    memset(&caps, 0, sizeof(caps));
    memset(&regions, 0, sizeof(regions));
    memset(&mapped, 0, sizeof(mapped));
    memset(&io, 0, sizeof(io));

    caps.vendor_id = NUS_VIRTIO_PCI_VENDOR_ID;
    caps.device_id = 0x1042u;
    caps.count = 2u;
    caps.entries[0].cfg_type = NUS_VIRTIO_PCI_CAP_COMMON;
    caps.entries[0].bar = 0u;
    caps.entries[0].offset = 0x10u;
    caps.entries[0].length = 56u;
    caps.entries[1].cfg_type = NUS_VIRTIO_PCI_CAP_DEVICE;
    caps.entries[1].bar = 1u;
    caps.entries[1].offset = 0x40u;
    caps.entries[1].length = 8u;

    bars[0].physical_base = 0x1000u;
    bars[0].size = 0x1000u;
    bars[0].assigned = 1u;
    bars[1].physical_base = 0x2000u;
    bars[1].size = 0x1000u;
    bars[1].assigned = 1u;

    fake.common[21] = 0x17u;
    fake.device[0] = 0x00u;
    fake.device[1] = 0x20u;

    assert(nus_virtio_blk_map_config_capabilities(
        &caps, bars, map_region, &fake, &regions, &mapped, &io) == 0);
    assert(fake.calls == 2u);
    assert(nus_virtio_blk_config_read_capacity(&io, &sectors) == 0);
    assert(sectors == 8192u);
    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == 0);
    assert(capacity.sectors == 8192u);
    assert(capacity.bytes == 4194304u);

    caps.count = 1u;
    fake.calls = 0u;
    assert(nus_virtio_blk_map_config_capabilities(
        &caps, bars, map_region, &fake, &regions, &mapped, &io) == -5);
    assert_outputs_cleared(&regions, &mapped, &io);

    caps.count = 2u;
    fake.fail_device = 1u;
    fake.calls = 0u;
    assert(nus_virtio_blk_map_config_capabilities(
        &caps, bars, map_region, &fake, &regions, &mapped, &io) == -8);
    assert(fake.calls == 2u);
    assert_outputs_cleared(&regions, &mapped, &io);

    fake.fail_device = 0u;
    caps.count = 3u;
    caps.entries[2] = caps.entries[0];
    assert(nus_virtio_blk_map_config_capabilities(
        &caps, bars, map_region, &fake, &regions, &mapped, &io) == -3);
    assert_outputs_cleared(&regions, &mapped, &io);

    caps.count = 2u;
    caps.entries[0].length = 55u;
    assert(nus_virtio_blk_map_config_capabilities(
        &caps, bars, map_region, &fake, &regions, &mapped, &io) == -6);
    assert_outputs_cleared(&regions, &mapped, &io);
    assert(nus_virtio_blk_map_config_capabilities(
        NULL, bars, map_region, &fake, &regions, &mapped, &io) == -1);
    assert_outputs_cleared(&regions, &mapped, &io);

    puts("Phase 557 VirtIO Block capability mapping: PASS");
    return 0;
}
