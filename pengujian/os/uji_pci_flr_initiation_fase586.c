#include "../../src/runtime/os/arch/x86_64/pci-config.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_pci {
    uint32_t address;
    uint32_t config[64];
    unsigned lock_depth;
    unsigned writes16;
    unsigned delay_calls;
    uint16_t last_write16;
    uint16_t last_write_port;
    uint32_t delayed_us;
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

static uint16_t fake_in16(void *context, uint16_t port) {
    fake_pci *fake = (fake_pci *)context;
    uint16_t offset = (uint16_t)(fake->address & 0xFCu);
    uint32_t value = fake->config[offset / 4u];
    assert(port == (uint16_t)(NUS_PCI_CONFIG_DATA_PORT + (offset & 2u)));
    if ((offset & 2u) != 0u) return (uint16_t)(value >> 16);
    return (uint16_t)value;
}

static void fake_out16(void *context, uint16_t port, uint16_t value) {
    fake_pci *fake = (fake_pci *)context;
    uint16_t offset = (uint16_t)(fake->address & 0xFCu);
    uint32_t *target = &fake->config[offset / 4u];
    assert(port == (uint16_t)(NUS_PCI_CONFIG_DATA_PORT + (offset & 2u)));
    ++fake->writes16;
    fake->last_write16 = value;
    fake->last_write_port = port;
    if ((offset & 2u) != 0u)
        *target = (*target & 0x0000FFFFu) | ((uint32_t)value << 16);
    else
        *target = (*target & 0xFFFF0000u) | (uint32_t)value;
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

static void fake_delay(void *context, uint32_t delay_us) {
    fake_pci *fake = (fake_pci *)context;
    assert(fake->lock_depth == 0u);
    ++fake->delay_calls;
    fake->delayed_us = delay_us;
}

static void reset_device(fake_pci *fake) {
    unsigned int i;
    fake->address = 0u;
    fake->lock_depth = 0u;
    fake->writes16 = 0u;
    fake->delay_calls = 0u;
    fake->last_write16 = 0u;
    fake->last_write_port = 0u;
    fake->delayed_us = 0u;
    for (i = 0u; i < 64u; ++i) fake->config[i] = 0u;
}

static void setup_flr_device(fake_pci *fake, uint8_t supported,
                             uint16_t command) {
    fake->config[0x04u / 4u] = (1u << 20) | (uint32_t)command;
    fake->config[0x34u / 4u] = 0x40u;
    fake->config[0x40u / 4u] = 0x10u;
    fake->config[0x44u / 4u] = (uint32_t)supported << 28;
}

static nus_pci_flr_quiesce ready_evidence(void) {
    nus_pci_flr_quiesce q = {1u, 1u, 1u, 1u};
    return q;
}

int main(void) {
    fake_pci fake;
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_io16 io16 = {&fake, fake_in16, fake_out16};
    nus_pci_cf8cfc pci;
    nus_pci_flr_quiesce q = ready_evidence();

    reset_device(&fake);
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    setup_flr_device(&fake, 1u, 0u);
    assert(nus_pci_cf8cfc_initiate_flr(
        &pci, &io16, 0u, 1u, 0u, &q, fake_delay, &fake) == 0);
    assert(fake.writes16 == 1u);
    assert(fake.last_write_port == NUS_PCI_CONFIG_DATA_PORT);
    assert((fake.last_write16 & NUS_PCI_FLR_DEVICE_CONTROL_BIT) != 0u);
    assert(fake.delay_calls == 1u);
    assert(fake.delayed_us == NUS_PCI_FLR_MINIMUM_DELAY_US);
    assert(fake.lock_depth == 0u);

    reset_device(&fake);
    setup_flr_device(&fake, 1u, NUS_PCI_COMMAND_BUS_MASTER);
    assert(nus_pci_cf8cfc_initiate_flr(
        &pci, &io16, 0u, 1u, 0u, &q, fake_delay, &fake) == -3);
    assert(fake.writes16 == 0u && fake.delay_calls == 0u);

    reset_device(&fake);
    setup_flr_device(&fake, 0u, 0u);
    assert(nus_pci_cf8cfc_initiate_flr(
        &pci, &io16, 0u, 1u, 0u, &q, fake_delay, &fake) == -4);
    assert(fake.writes16 == 0u && fake.delay_calls == 0u);

    reset_device(&fake);
    setup_flr_device(&fake, 1u, 0u);
    q.dma_requests_retired = 0u;
    assert(nus_pci_cf8cfc_initiate_flr(
        &pci, &io16, 0u, 1u, 0u, &q, fake_delay, &fake) == -2);
    assert(fake.writes16 == 0u && fake.delay_calls == 0u);

    q = ready_evidence();
    assert(nus_pci_cf8cfc_initiate_flr(
        &pci, &io16, 0u, 32u, 0u, &q, fake_delay, &fake) == -1);
    assert(nus_pci_cf8cfc_initiate_flr(
        &pci, &io16, 0u, 1u, 0u, &q, 0, &fake) == -1);
    assert(fake.lock_depth == 0u);

    puts("[LULUS] Phase 586 guarded PCIe FLR initiation");
    return 0;
}
