#include "../../src/runtime/os/arch/x86_64/pci-config.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_pci {
    uint32_t address;
    uint32_t config[64];
    unsigned lock_depth;
    unsigned reads;
    unsigned writes;
} fake_pci;

static uint32_t fake_in32(void *context, uint16_t port) {
    fake_pci *fake = (fake_pci *)context;
    uint16_t offset;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    offset = (uint16_t)(fake->address & 0xFCu);
    ++fake->reads;
    return fake->config[offset / 4u];
}

static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_pci *fake = (fake_pci *)context;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    fake->address = value;
    ++fake->writes;
}

static void fake_lock(void *context) {
    fake_pci *fake = (fake_pci *)context;
    assert(fake->lock_depth == 0u);
    fake->lock_depth = 1u;
}

static void fake_unlock(void *context) {
    fake_pci *fake = (fake_pci *)context;
    assert(fake->lock_depth == 1u);
    fake->lock_depth = 0u;
}

static void reset_device(fake_pci *fake) {
    unsigned int i;
    fake->address = 0u;
    fake->reads = 0u;
    fake->writes = 0u;
    fake->lock_depth = 0u;
    for (i = 0u; i < 64u; ++i) fake->config[i] = 0u;
}

static void setup_pcie(fake_pci *fake, uint8_t next, uint8_t flr) {
    fake->config[0x04u / 4u] = (1u << 20);
    fake->config[0x34u / 4u] = 0x40u;
    fake->config[0x40u / 4u] = (uint32_t)0x10u | ((uint32_t)next << 8);
    fake->config[0x44u / 4u] = (uint32_t)flr << 28;
}

int main(void) {
    fake_pci fake;
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_cf8cfc pci;
    nus_pci_pcie_flr_info info;

    reset_device(&fake);
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    setup_pcie(&fake, 0u, 1u);
    assert(nus_pci_cf8cfc_discover_flr(&pci, 0u, 1u, 0u, &info) == 0);
    assert(info.pcie_capability_found == 1u);
    assert(info.pcie_capability_offset == 0x40u);
    assert(info.flr_supported == 1u);
    assert(fake.lock_depth == 0u);

    reset_device(&fake);
    setup_pcie(&fake, 0u, 0u);
    assert(nus_pci_cf8cfc_discover_flr(&pci, 0u, 1u, 0u, &info) == 0);
    assert(info.pcie_capability_found == 1u);
    assert(info.flr_supported == 0u);

    reset_device(&fake);
    assert(nus_pci_cf8cfc_discover_flr(&pci, 0u, 1u, 0u, &info) == 0);
    assert(info.pcie_capability_found == 0u);
    assert(info.flr_supported == 0u);

    reset_device(&fake);
    fake.config[0x04u / 4u] = (1u << 20);
    fake.config[0x34u / 4u] = 0x20u;
    assert(nus_pci_cf8cfc_discover_flr(&pci, 0u, 1u, 0u, &info) == -2);
    assert(info.pcie_capability_found == 0u);

    reset_device(&fake);
    setup_pcie(&fake, 0x40u, 1u);
    assert(nus_pci_cf8cfc_discover_flr(&pci, 0u, 1u, 0u, &info) == -2);
    assert(info.pcie_capability_found == 0u);
    assert(fake.lock_depth == 0u);

    assert(nus_pci_cf8cfc_discover_flr(&pci, 0u, 32u, 0u, &info) == -1);
    assert(nus_pci_cf8cfc_discover_flr(&pci, 0u, 1u, 0u, 0) == -1);
    puts("[LULUS] Phase 585 PCIe FLR capability discovery");
    return 0;
}
