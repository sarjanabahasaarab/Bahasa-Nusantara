#include "../../src/runtime/os/arch/x86_64/virtio-mmio-map.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_pci {
    uint32_t address;
    uint32_t bars[6];
    unsigned locks, unlocks, reads, writes, maps;
    uint64_t mapped_physical;
    uint32_t mapped_length;
    uint8_t memory[256];
} fake_pci;

static uint32_t fake_in32(void *context, uint16_t port) {
    fake_pci *f = (fake_pci *)context;
    uint16_t offset;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    ++f->reads;
    offset = (uint16_t)(f->address & 0xFCu);
    if (offset < 0x10u || offset > 0x24u) return 0u;
    return f->bars[(offset - 0x10u) / 4u];
}
static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_pci *f = (fake_pci *)context;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    ++f->writes;
    f->address = value;
}
static void fake_lock(void *context) { ++((fake_pci *)context)->locks; }
static void fake_unlock(void *context) { ++((fake_pci *)context)->unlocks; }
static volatile uint8_t *map_fake(void *context, uint64_t physical,
                                  uint32_t length) {
    fake_pci *f = (fake_pci *)context;
    ++f->maps;
    f->mapped_physical = physical;
    f->mapped_length = length;
    if (length > sizeof(f->memory)) return 0;
    return f->memory;
}

int main(void) {
    fake_pci fake = {0};
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_cf8cfc pci;
    nus_virtio_pci_capability cap = {1u, 0u, 0x1000u, 0x80u, 0u, 0u};
    nus_virtio_mmio_region region;

    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);
    fake.bars[0] = 0xFEBF0000u;

    /* The integration reads the BAR atomically and maps the capability slice. */
    assert(nus_virtio_pci_map_configured_bar(
        &pci, 0u, 3u, 0u, 0u, 0u, 0x4000u, &cap,
        map_fake, &fake, &region) == 0);
    assert(fake.maps == 1u);
    assert(fake.mapped_physical == UINT64_C(0xFEBF1000));
    assert(fake.mapped_length == 0x80u);
    assert(region.physical_address == fake.mapped_physical);
    assert(region.length == 0x80u);
    assert(region.virtual_address == fake.memory);
    assert(fake.locks == 1u && fake.unlocks == 1u);

    /* A 64-bit BAR pair is read under one uninterrupted CF8/CFC lock. */
    fake.bars[1] = 0x00000000u;
    fake.bars[2] = 0x00004004u;
    fake.bars[3] = 0x00000012u;
    cap.bar = 2u;
    cap.offset = 0x200u;
    cap.length = 0x40u;
    {
        unsigned locks_before = fake.locks;
        assert(nus_virtio_pci_map_configured_bar(
            &pci, 0u, 3u, 0u, 0u, 2u, 0x4000u, &cap,
            map_fake, &fake, &region) == 0);
        assert(fake.locks == locks_before + 1u);
    }
    assert(fake.mapped_physical == UINT64_C(0x0000001200004200));
    assert(fake.maps == 2u);

    /* Capability must refer to the BAR being decoded. */
    cap.bar = 1u;
    assert(nus_virtio_pci_map_configured_bar(
        &pci, 0u, 3u, 0u, 0u, 0u, 0x4000u, &cap,
        map_fake, &fake, &region) == -3);
    assert(fake.maps == 2u);

    /* Unassigned BARs and I/O BARs must never reach the mapper. */
    cap.bar = 0u;
    fake.bars[0] = 0u;
    assert(nus_virtio_pci_map_configured_bar(
        &pci, 0u, 3u, 0u, 0u, 0u, 0x4000u, &cap,
        map_fake, &fake, &region) == -5);
    fake.bars[0] = 0x0000C001u;
    assert(nus_virtio_pci_map_configured_bar(
        &pci, 0u, 3u, 0u, 0u, 0u, 0x4000u, &cap,
        map_fake, &fake, &region) == -5);
    assert(fake.maps == 2u);

    /* Capability out of bounds is rejected before mapping. */
    fake.bars[0] = 0xFEBF0000u;
    cap.offset = 0x3F80u;
    cap.length = 0x100u;
    assert(nus_virtio_pci_map_configured_bar(
        &pci, 0u, 3u, 0u, 0u, 0u, 0x4000u, &cap,
        map_fake, &fake, &region) == -8);
    assert(fake.maps == 2u);

    puts("Phase 543 PCI BAR to VirtIO MMIO integration: PASS");
    return 0;
}
