/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/pci-config.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_pci {
    uint32_t address;
    uint16_t command;
    unsigned writes16;
    unsigned reads16;
    unsigned locks;
    unsigned unlocks;
    int ignore_memory_enable;
} fake_pci;

static uint32_t in32(void *context, uint16_t port) {
    (void)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    return 0u;
}
static void out32(void *context, uint16_t port, uint32_t value) {
    fake_pci *f = (fake_pci *)context;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    f->address = value;
}
static uint16_t in16(void *context, uint16_t port) {
    fake_pci *f = (fake_pci *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    ++f->reads16;
    return f->command;
}
static void out16(void *context, uint16_t port, uint16_t value) {
    fake_pci *f = (fake_pci *)context;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    ++f->writes16;
    if (!f->ignore_memory_enable ||
        (value & NUS_PCI_COMMAND_MEMORY_SPACE) == 0u) {
        f->command = value;
    }
}
static void lock_pci(void *context) { ++((fake_pci *)context)->locks; }
static void unlock_pci(void *context) { ++((fake_pci *)context)->unlocks; }

int main(void) {
    fake_pci f = {0};
    nus_pci_io io = {&f, in32, out32, lock_pci, unlock_pci};
    nus_pci_io16 io16 = {&f, in16, out16};
    nus_pci_cf8cfc pci;

    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    /* A successful command write must be confirmed by a second read. */
    f.command = 0x0005u; /* Preserve I/O and Bus Master bits. */
    assert(nus_pci_cf8cfc_enable_memory_space(&pci, &io16, 2u, 3u, 1u) == 0);
    assert(f.command == 0x0007u);
    assert(f.reads16 == 2u && f.writes16 == 1u);
    assert(f.address == (0x80000000u | (2u << 16) | (3u << 11) |
                         (1u << 8) | NUS_PCI_COMMAND_OFFSET));
    assert(f.locks == 1u && f.unlocks == 1u);

    /* A device/bridge that refuses the bit must not be reported as enabled. */
    f.command = 0x0001u;
    f.ignore_memory_enable = 1;
    assert(nus_pci_cf8cfc_enable_memory_space(&pci, &io16, 2u, 3u, 1u) == -3);
    assert((f.command & NUS_PCI_COMMAND_MEMORY_SPACE) == 0u);
    assert(f.reads16 == 4u && f.writes16 == 2u);
    assert(f.locks == 2u && f.unlocks == 2u);

    /* Invalid BDF and missing callbacks are rejected without touching ports. */
    assert(nus_pci_cf8cfc_enable_memory_space(&pci, &io16, 0u, 32u, 0u) == -1);
    assert(nus_pci_cf8cfc_enable_memory_space(&pci, 0, 0u, 1u, 0u) == -2);
    assert(f.reads16 == 4u && f.writes16 == 2u);
    assert(f.locks == 2u && f.unlocks == 2u);

    puts("[LULUS] Phase 562 PCI Memory Space Enable readback");
    return 0;
}
