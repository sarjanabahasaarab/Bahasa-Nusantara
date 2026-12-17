#include "../../src/runtime/os/arch/x86_64/pci-config.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_ports {
    uint16_t last_port;
    uint32_t address;
    uint32_t result;
    unsigned reads;
    unsigned writes;
    unsigned locks;
    unsigned unlocks;
} fake_ports;

static uint32_t fake_in32(void *context, uint16_t port) {
    fake_ports *fake = (fake_ports *)context;
    fake->last_port = port;
    fake->reads++;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    return fake->result;
}
static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_ports *fake = (fake_ports *)context;
    fake->last_port = port;
    fake->writes++;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    fake->address = value;
}
static void fake_lock(void *context) { ((fake_ports *)context)->locks++; }
static void fake_unlock(void *context) { ((fake_ports *)context)->unlocks++; }

int main(void) {
    fake_ports fake = {0};
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_io unlocked_io = {&fake, fake_in32, fake_out32, 0, 0};
    nus_pci_cf8cfc pci;
    uint32_t value = 0;

    assert(nus_pci_cf8cfc_init(&pci, &io, 0, 255) == 0);
    assert(nus_pci_cf8cfc_init(&pci, &unlocked_io, 0, 255) == -2);
    fake.result = 0x12348086u;
    assert(nus_pci_cf8cfc_read32(&pci, 2, 3, 1, 0x08, &value) == 0);
    assert(value == 0x12348086u);
    assert(fake.address == (0x80000000u | (2u << 16) | (3u << 11) | (1u << 8) | 8u));
    assert(fake.writes == 1 && fake.reads == 1);
    assert(fake.locks == 1 && fake.unlocks == 1);

    assert(nus_pci_cf8cfc_read32(&pci, 0, 32, 0, 0, &value) == -1);
    assert(nus_pci_cf8cfc_read32(&pci, 0, 0, 8, 0, &value) == -1);
    assert(nus_pci_cf8cfc_read32(&pci, 0, 0, 0, 2, &value) == -1);
    assert(nus_pci_cf8cfc_read32(&pci, 0, 0, 0, 256, &value) == -1);
    assert(nus_pci_cf8cfc_read32(&pci, 0, 0, 0, 0, 0) == -1);
    assert(fake.writes == 1 && fake.reads == 1);

    puts("[LULUS] Phase 525: PCI CF8/CFC read-only transport, BDF validation, and locking contract.");
    return 0;
}
