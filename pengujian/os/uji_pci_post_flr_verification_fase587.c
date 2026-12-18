#include "../../src/runtime/os/arch/x86_64/pci-config.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_pci {
    uint32_t address;
    uint32_t config[64];
    unsigned lock_depth;
} fake_pci;

static uint32_t fake_in32(void *context, uint16_t port) {
    fake_pci *fake = (fake_pci *)context;
    uint16_t offset;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    offset = (uint16_t)(fake->address & 0xFCu);
    return fake->config[offset / 4u];
}

static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_pci *fake = (fake_pci *)context;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    fake->address = value;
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

static void setup_device(fake_pci *fake, uint16_t vendor, uint16_t device,
                         uint16_t command) {
    unsigned int i;
    fake->address = 0u;
    fake->lock_depth = 0u;
    for (i = 0u; i < 64u; ++i) fake->config[i] = 0u;
    fake->config[0x00u / 4u] = ((uint32_t)device << 16) | vendor;
    fake->config[0x04u / 4u] = command;
    fake->config[0x08u / 4u] = 0x02030401u;
    fake->config[0x0Cu / 4u] = 0x00800000u;
}

int main(void) {
    fake_pci fake;
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_cf8cfc pci;
    nus_pci_post_flr_snapshot snapshot;

    setup_device(&fake, 0x1AF4u, 0x1001u, NUS_PCI_COMMAND_MEMORY_SPACE);
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    assert(nus_pci_cf8cfc_verify_post_flr(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, &snapshot) == 0);
    assert(snapshot.vendor_id == 0x1AF4u);
    assert(snapshot.device_id == 0x1001u);
    assert(snapshot.command == NUS_PCI_COMMAND_MEMORY_SPACE);
    assert(snapshot.revision_id == 1u);
    assert(snapshot.programming_interface == 0x04u);
    assert(snapshot.subclass == 0x03u);
    assert(snapshot.class_code == 0x02u);
    assert(snapshot.header_type == 0x80u);
    assert(fake.lock_depth == 0u);

    assert(nus_pci_cf8cfc_verify_post_flr(
        &pci, 0u, 2u, 0u, 0x1234u, 0x1001u, &snapshot) == -3);
    assert(snapshot.vendor_id == 0u);
    assert(snapshot.device_id == 0u);
    assert(fake.lock_depth == 0u);

    fake.config[0x04u / 4u] |= NUS_PCI_COMMAND_BUS_MASTER;
    assert(nus_pci_cf8cfc_verify_post_flr(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, &snapshot) == -4);
    assert(snapshot.vendor_id == 0u);
    assert(snapshot.command == 0u);
    assert(fake.lock_depth == 0u);

    setup_device(&fake, 0xFFFFu, 0xFFFFu, 0u);
    assert(nus_pci_cf8cfc_verify_post_flr(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, &snapshot) == -2);

    setup_device(&fake, 0x1AF4u, 0x1001u, 0u);
    assert(nus_pci_cf8cfc_verify_post_flr(
        &pci, 0u, 32u, 0u, 0x1AF4u, 0x1001u, &snapshot) == -1);
    assert(nus_pci_cf8cfc_verify_post_flr(
        &pci, 0u, 2u, 0u, 0u, 0x1001u, &snapshot) == -1);
    assert(nus_pci_cf8cfc_verify_post_flr(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, 0) == -1);
    assert(fake.lock_depth == 0u);

    puts("[LULUS] Phase 587 post-FLR PCI identity verification");
    return 0;
}
