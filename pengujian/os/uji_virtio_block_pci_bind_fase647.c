#include "../../src/runtime/os/arch/x86_64/virtio-block-pci-bind.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_mapper {
    _Alignas(8) volatile uint8_t common[56];
    _Alignas(8) volatile uint8_t device[8];
    _Alignas(8) volatile uint8_t notify[64];
    uint32_t calls;
    uint8_t fail_notify;
    uint32_t writes;
    uint32_t barriers;
} fake_mapper;

static volatile uint8_t *map_region(void *opaque, uint64_t physical,
                                    uint32_t length) {
    fake_mapper *fake = (fake_mapper *)opaque;
    ++fake->calls;
    if (physical == 0x1100u && length == 56u) return fake->common;
    if (physical == 0x2040u && length == 8u) return fake->device;
    if (physical == 0x1200u && length == 64u && fake->fail_notify == 0u)
        return fake->notify;
    return NULL;
}
static int write16(void *opaque, volatile uint8_t *base,
                   uint32_t offset, uint16_t value) {
    fake_mapper *fake = (fake_mapper *)opaque;
    assert(base == fake->notify);
    assert(offset + 2u <= sizeof(fake->notify));
    fake->notify[offset] = (uint8_t)value;
    fake->notify[offset + 1u] = (uint8_t)(value >> 8);
    ++fake->writes;
    return 0;
}
static int barrier(void *opaque) {
    ++((fake_mapper *)opaque)->barriers;
    return 0;
}

static void assert_cleared(const nus_virtio_blk_pci_binding *binding) {
    assert(binding->initialized == 0u);
    assert(binding->config_regions.common.virtual_address == NULL);
    assert(binding->config_regions.device.virtual_address == NULL);
    assert(binding->notify_region.virtual_address == NULL);
    assert(binding->common_io.read == NULL);
    assert(binding->notify_io.write == NULL);
}

int main(void) {
    fake_mapper fake;
    nus_virtio_pci_capability_set caps;
    nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT] = {{0u}};
    nus_virtio_pci_notify_platform platform;
    nus_virtio_blk_pci_binding binding;
    nus_virtio_blk_pci_binding overlap_binding;
    uint64_t sectors = 0u;

    memset(&fake, 0, sizeof(fake));
    memset(&caps, 0, sizeof(caps));
    memset(&platform, 0, sizeof(platform));
    memset(&binding, 0, sizeof(binding));
    memset(&overlap_binding, 0, sizeof(overlap_binding));

    caps.vendor_id = NUS_VIRTIO_PCI_VENDOR_ID;
    caps.device_id = NUS_VIRTIO_BLK_PCI_DEVICE_ID;
    caps.count = 3u;
    caps.entries[0].cfg_type = NUS_VIRTIO_PCI_CAP_COMMON;
    caps.entries[0].bar = 0u;
    caps.entries[0].offset = 0x100u;
    caps.entries[0].length = 56u;
    caps.entries[1].cfg_type = NUS_VIRTIO_PCI_CAP_NOTIFY;
    caps.entries[1].bar = 0u;
    caps.entries[1].offset = 0x200u;
    caps.entries[1].length = 64u;
    caps.entries[1].notify_multiplier = 4u;
    caps.entries[1].has_notify_multiplier = 1u;
    caps.entries[2].cfg_type = NUS_VIRTIO_PCI_CAP_DEVICE;
    caps.entries[2].bar = 1u;
    caps.entries[2].offset = 0x40u;
    caps.entries[2].length = 8u;

    bars[0].physical_base = 0x1000u;
    bars[0].size = 0x1000u;
    bars[0].assigned = 1u;
    bars[1].physical_base = 0x2000u;
    bars[1].size = 0x1000u;
    bars[1].assigned = 1u;

    platform.write16 = write16;
    platform.write_barrier = barrier;
    platform.context = &fake;

    fake.common[21] = 0x17u;
    fake.device[0] = 0x00u;
    fake.device[1] = 0x20u;

    assert(nus_virtio_blk_pci_bind_mapped(
        &caps, bars, map_region, &fake, &platform, &binding) == 0);
    assert(binding.initialized == 1u);
    assert(fake.calls == 3u);
    assert(binding.common_io.length == 56u);
    assert(binding.common_io.read != NULL && binding.common_io.write != NULL);
    assert(binding.config_io.read_device != NULL);
    assert(nus_virtio_blk_config_read_capacity(&binding.config_io, &sectors) == 0);
    assert(sectors == 8192u);
    assert(binding.notify_io.length == 64u);
    assert(binding.notify_io.offset_multiplier == 4u);
    assert(binding.notify_io.write != NULL);
    assert(binding.notify_io.write_barrier != NULL);
    assert(nus_virtio_blk_pci_bind_mapped(
        &caps, bars, map_region, &fake, &platform, &binding) == -7);
    assert(binding.initialized == 1u);

    /* Binding exposes callbacks only; it does not ring a doorbell or DMA. */
    assert(fake.writes == 0u && fake.barriers == 0u);

    fake.fail_notify = 1u;
    memset(&binding, 0xA5, sizeof(binding));
    fake.calls = 0u;
    assert(nus_virtio_blk_pci_bind_mapped(
        &caps, bars, map_region, &fake, &platform, &binding) != 0);
    assert_cleared(&binding);

    fake.fail_notify = 0u;
    assert(nus_virtio_blk_pci_bind_mapped(
        (const nus_virtio_pci_capability_set *)(const void *)&overlap_binding,
        bars, map_region, &fake, &platform, &overlap_binding) == -3);

    puts("[LULUS] Phase 647: VirtIO Block PCI BAR/MMIO binding.");
    return 0;
}
