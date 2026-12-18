/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/pci-config.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_ports {
    uint32_t address;
    uint16_t command;
    uint16_t written_command;
    unsigned reads16, writes16, locks, unlocks;
} fake_ports;

static uint32_t fake_in32(void *context, uint16_t port) {
    (void)context; assert(port == NUS_PCI_CONFIG_DATA_PORT); return 0u;
}
static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_ports *f = (fake_ports *)context;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT); f->address = value;
}
static uint16_t fake_in16(void *context, uint16_t port) {
    fake_ports *f = (fake_ports *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT); ++f->reads16; return f->command;
}
static void fake_out16(void *context, uint16_t port, uint16_t value) {
    fake_ports *f = (fake_ports *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    ++f->writes16; f->written_command = value; f->command = value;
}
static void fake_lock(void *context) { ++((fake_ports *)context)->locks; }
static void fake_unlock(void *context) { ++((fake_ports *)context)->unlocks; }

int main(void) {
    fake_ports fake = {0};
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_io16 io16 = {&fake, fake_in16, fake_out16};
    nus_pci_cf8cfc pci;
    nus_pci_dma_ready ready = {1u, 1u, 1u, 1u};

    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    /* Refuse BME before the DMA resources and queue are ready. */
    fake.command = NUS_PCI_COMMAND_MEMORY_SPACE;
    ready.queues_configured = 0u;
    assert(nus_pci_cf8cfc_enable_bus_master(&pci, &io16, 2u, 3u, 1u, &ready) == -3);
    assert(fake.reads16 == 0u && fake.writes16 == 0u);
    ready.queues_configured = 1u;

    /* Refuse to enable bus mastering when memory decoding is disabled. */
    fake.command = 0x0001u;
    assert(nus_pci_cf8cfc_enable_bus_master(&pci, &io16, 2u, 3u, 1u, &ready) == -4);
    assert(fake.writes16 == 0u);

    /* Enable BME using a 16-bit command write and verify it by readback. */
    fake.command = 0x0003u;
    assert(nus_pci_cf8cfc_enable_bus_master(&pci, &io16, 2u, 3u, 1u, &ready) == 0);
    assert(fake.address == (0x80000000u | (2u << 16) | (3u << 11) |
                            (1u << 8) | NUS_PCI_COMMAND_OFFSET));
    assert(fake.reads16 == 3u && fake.writes16 == 1u);
    assert(fake.written_command == 0x0007u);
    assert((fake.command & (NUS_PCI_COMMAND_MEMORY_SPACE |
                            NUS_PCI_COMMAND_BUS_MASTER)) == 0x0006u);
    assert(fake.locks == 2u && fake.unlocks == 2u);

    /* Invalid BDF must be rejected before privileged native port I/O. */
    assert(nus_pci_cf8cfc_enable_bus_master_native(&pci, 0u, 32u, 0u, &ready) == -1);
    assert(fake.locks == 2u && fake.unlocks == 2u);
    puts("[LULUS] Phase 550 guarded PCI Bus Master Enable contract");
    return 0;
}
