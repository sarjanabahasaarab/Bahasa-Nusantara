#include "../../src/runtime/os/arch/x86_64/virtio-post-flr-bar.h"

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

static void setup_device(fake_pci *fake, uint32_t bar0) {
    unsigned int i;
    fake->address = 0u;
    fake->lock_depth = 0u;
    for (i = 0u; i < 64u; ++i) fake->config[i] = 0u;
    fake->config[0x00u / 4u] = 0x10011AF4u;
    fake->config[0x04u / 4u] = NUS_PCI_COMMAND_MEMORY_SPACE;
    fake->config[0x08u / 4u] = 0x02030401u;
    fake->config[0x0Cu / 4u] = 0x00000000u;
    fake->config[0x10u / 4u] = bar0;
}

int main(void) {
    fake_pci fake;
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_cf8cfc pci;
    nus_pci_post_flr_memory_bar result;

    setup_device(&fake, 0xFEBF0000u);
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);
    assert(nus_pci_cf8cfc_verify_post_flr_memory_bar(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, 0u, &result) == 0);
    assert(result.device.vendor_id == 0x1AF4u);
    assert(result.device.device_id == 0x1001u);
    assert(result.bar_index == 0u);
    assert(result.bar.physical_base == UINT64_C(0xFEBF0000));
    assert(result.bar.assigned == 1u);
    assert(result.bar.is_io == 0u);
    assert(fake.lock_depth == 0u);

    setup_device(&fake, 0u);
    assert(nus_pci_cf8cfc_verify_post_flr_memory_bar(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, 0u, &result) == -4);
    assert(result.bar.assigned == 0u);
    assert(result.device.vendor_id == 0u);

    setup_device(&fake, 0xFEBF0001u);
    assert(nus_pci_cf8cfc_verify_post_flr_memory_bar(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, 0u, &result) == -3);
    assert(result.bar.physical_base == 0u);

    setup_device(&fake, 0xFEBF0000u);
    assert(nus_pci_cf8cfc_verify_post_flr_memory_bar(
        &pci, 0u, 2u, 0u, 0x1234u, 0x1001u, 0u, &result) == -1);
    assert(nus_pci_cf8cfc_verify_post_flr_memory_bar(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, 6u, &result) == -2);
    assert(nus_pci_cf8cfc_verify_post_flr_memory_bar(
        &pci, 0u, 2u, 0u, 0x1AF4u, 0x1001u, 0u, 0) == -1);
    assert(fake.lock_depth == 0u);

    puts("[LULUS] Phase 588 post-FLR memory BAR validation");
    return 0;
}
