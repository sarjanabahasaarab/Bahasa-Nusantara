#include "../../src/runtime/os/arch/x86_64/pci-config.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_ports {
    uint32_t address;
    uint16_t command;
    uint16_t written_command;
    unsigned writes32, reads16, writes16, locks, unlocks;
} fake_ports;

static uint32_t fake_in32(void *context, uint16_t port) {
    (void)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    return 0u;
}
static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_ports *f = (fake_ports *)context;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    ++f->writes32;
    f->address = value;
}
static uint16_t fake_in16(void *context, uint16_t port) {
    fake_ports *f = (fake_ports *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    ++f->reads16;
    return f->command;
}
static void fake_out16(void *context, uint16_t port, uint16_t value) {
    fake_ports *f = (fake_ports *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    ++f->writes16;
    f->written_command = value;
    f->command = value; /* Model the PCI Command register readback. */
}
static void fake_lock(void *context) { ++((fake_ports *)context)->locks; }
static void fake_unlock(void *context) { ++((fake_ports *)context)->unlocks; }

int main(void) {
    fake_ports fake = {0};
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_io16 io16 = {&fake, fake_in16, fake_out16};
    nus_pci_cf8cfc pci;

    assert(nus_pci_cf8cfc_init(&pci, &io, 0, 255) == 0);
    fake.command = 0x0005u; /* I/O Enable + Bus Master Enable already set. */
    assert(nus_pci_cf8cfc_enable_memory_space(&pci, &io16, 2u, 3u, 1u) == 0);
    assert(fake.address == (0x80000000u | (2u << 16) | (3u << 11) |
                            (1u << 8) | NUS_PCI_COMMAND_OFFSET));
    assert(fake.reads16 == 1u && fake.writes16 == 1u);
    assert(fake.written_command == 0x0007u);
    assert((fake.written_command & 0x0004u) != 0u); /* Bus Master unchanged. */
    assert(fake.locks == 1u && fake.unlocks == 1u);

    assert(nus_pci_cf8cfc_enable_memory_space(&pci, &io16, 0u, 32u, 0u) == -1);
    assert(fake.reads16 == 1u && fake.writes16 == 1u);
    assert(fake.locks == 1u && fake.unlocks == 1u);

    assert(nus_pci_cf8cfc_enable_memory_space(&pci, 0, 0u, 1u, 0u) == -2);
    puts("Phase 540 PCI Memory Space Enable tests: PASS");
    return 0;
}
