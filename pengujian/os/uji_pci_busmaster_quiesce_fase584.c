#include "../../src/runtime/os/arch/x86_64/pci-config.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct mock_pci {
    uint32_t address;
    uint16_t command;
    unsigned lock_depth;
    unsigned writes;
} mock_pci;

static uint32_t mock_in32(void *context, uint16_t port) {
    mock_pci *mock = (mock_pci *)context;
    (void)port;
    return 0u;
}
static void mock_out32(void *context, uint16_t port, uint32_t value) {
    mock_pci *mock = (mock_pci *)context;
    if (port == NUS_PCI_CONFIG_ADDRESS_PORT) mock->address = value;
}
static void mock_lock(void *context) {
    mock_pci *mock = (mock_pci *)context;
    assert(mock->lock_depth == 0u);
    mock->lock_depth = 1u;
}
static void mock_unlock(void *context) {
    mock_pci *mock = (mock_pci *)context;
    assert(mock->lock_depth == 1u);
    mock->lock_depth = 0u;
}
static uint16_t mock_in16(void *context, uint16_t port) {
    mock_pci *mock = (mock_pci *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    assert((mock->address & 0xFCu) == NUS_PCI_COMMAND_OFFSET);
    return mock->command;
}
static void mock_out16(void *context, uint16_t port, uint16_t value) {
    mock_pci *mock = (mock_pci *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    assert((mock->address & 0xFCu) == NUS_PCI_COMMAND_OFFSET);
    mock->command = value;
    ++mock->writes;
}

int main(void) {
    mock_pci mock = { 0u, (uint16_t)(NUS_PCI_COMMAND_MEMORY_SPACE |
                                    NUS_PCI_COMMAND_BUS_MASTER | 0x0001u),
                      0u, 0u };
    nus_pci_io io = { &mock, mock_in32, mock_out32, mock_lock, mock_unlock };
    nus_pci_io16 io16 = { &mock, mock_in16, mock_out16 };
    nus_pci_cf8cfc pci;

    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 0u) == 0);
    assert(nus_pci_cf8cfc_disable_bus_master(
        &pci, &io16, 0u, 1u, 0u) == 0);
    assert((mock.command & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert((mock.command & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((mock.command & 0x0001u) != 0u);
    assert(mock.writes == 1u);
    assert(mock.lock_depth == 0u);

    /* Idempotent: disabling an already-disabled device remains safe. */
    assert(nus_pci_cf8cfc_disable_bus_master(
        &pci, &io16, 0u, 1u, 0u) == 0);
    assert(mock.writes == 2u);
    assert(mock.lock_depth == 0u);

    /* Invalid BDF is rejected before touching the config transport. */
    assert(nus_pci_cf8cfc_disable_bus_master(
        &pci, &io16, 0u, 32u, 0u) == -1);
    assert(mock.writes == 2u);
    puts("[LULUS] Phase 584 verified PCI Bus Master disable");
    return 0;
}
