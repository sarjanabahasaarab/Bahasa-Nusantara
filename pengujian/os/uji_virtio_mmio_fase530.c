#include "../../src/runtime/os/arch/x86_64/virtio-mmio-map.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct mapper_state {
    uint64_t physical;
    uint32_t length;
    unsigned calls;
    uint8_t bytes[128];
    int fail;
} mapper_state;

static volatile uint8_t *map_fake(void *context, uint64_t physical,
                                  uint32_t length) {
    mapper_state *state = (mapper_state *)context;
    state->physical = physical;
    state->length = length;
    ++state->calls;
    if (state->fail != 0 || length > sizeof(state->bytes)) return NULL;
    return state->bytes;
}

static void reset(nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT],
                  nus_virtio_pci_capability *capability,
                  mapper_state *mapper) {
    memset(bars, 0, sizeof(nus_pci_bar_resource) * NUS_PCI_BAR_COUNT);
    memset(capability, 0, sizeof(*capability));
    memset(mapper, 0, sizeof(*mapper));
    bars[2].physical_base = UINT64_C(0xFEBF0000);
    bars[2].size = UINT64_C(0x4000);
    bars[2].assigned = 1u;
    bars[2].is_64bit = 1u;
    capability->bar = 2u;
    capability->offset = 0x1000u;
    capability->length = 0x100u;
}

int main(void) {
    nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT];
    nus_virtio_pci_capability capability;
    nus_virtio_mmio_region region;
    mapper_state mapper;

    reset(bars, &capability, &mapper);
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == 0);
    assert(mapper.calls == 1u);
    assert(mapper.physical == UINT64_C(0xFEBF1000));
    assert(mapper.length == 0x100u);
    assert(region.physical_address == mapper.physical);
    assert(region.length == 0x100u);
    assert(region.virtual_address == mapper.bytes);

    capability.offset = 0x3F80u;
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == -8);
    assert(mapper.calls == 1u);

    reset(bars, &capability, &mapper);
    bars[2].is_io = 1u;
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == -6);
    assert(mapper.calls == 0u);

    reset(bars, &capability, &mapper);
    bars[2].assigned = 0u;
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == -5);

    reset(bars, &capability, &mapper);
    capability.bar = 6u;
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == -3);

    reset(bars, &capability, &mapper);
    bars[2].physical_base = UINT64_MAX - 0x800u;
    capability.offset = 0x1000u;
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == -9);
    assert(mapper.calls == 0u);

    reset(bars, &capability, &mapper);
    bars[2].physical_base = UINT64_MAX - UINT64_C(0x10FF);
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == -9);
    assert(mapper.calls == 0u);

    reset(bars, &capability, &mapper);
    mapper.fail = 1;
    assert(nus_virtio_pci_map_capability(&capability, bars, map_fake,
                                         &mapper, &region) == -10);
    assert(region.virtual_address == NULL && region.length == 0u);

    puts("[LULUS] Phase 530 validasi rentang dan pemetaan VirtIO MMIO");
    return 0;
}
