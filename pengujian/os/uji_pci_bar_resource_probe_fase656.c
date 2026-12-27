/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/pci-config.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_pci {
    uint32_t config[64];
    uint32_t masks[NUS_PCI_CONFIG_BAR_COUNT];
    uint8_t probing[NUS_PCI_CONFIG_BAR_COUNT];
    uint32_t address;
    unsigned int lock_depth;
} fake_pci;

static uint32_t fake_in32(void *context, uint16_t port) {
    fake_pci *f = (fake_pci *)context;
    uint16_t offset;
    unsigned int bar;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    offset = (uint16_t)(f->address & 0xFCu);
    if (offset >= 0x10u && offset <= 0x24u) {
        bar = (unsigned int)((offset - 0x10u) / 4u);
        if (f->probing[bar] != 0u) return f->masks[bar];
    }
    return f->config[offset / 4u];
}
static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_pci *f = (fake_pci *)context;
    uint16_t offset;
    unsigned int bar;
    if (port == NUS_PCI_CONFIG_ADDRESS_PORT) {
        f->address = value;
        return;
    }
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    offset = (uint16_t)(f->address & 0xFCu);
    if (offset >= 0x10u && offset <= 0x24u) {
        bar = (unsigned int)((offset - 0x10u) / 4u);
        if (value == UINT32_MAX) {
            assert((f->config[1] & (NUS_PCI_COMMAND_IO_SPACE |
                                    NUS_PCI_COMMAND_MEMORY_SPACE |
                                    NUS_PCI_COMMAND_BUS_MASTER)) == 0u);
            f->probing[bar] = 1u;
        }
        else {
            f->config[offset / 4u] = value;
            f->probing[bar] = 0u;
        }
    } else {
        f->config[offset / 4u] = value;
    }
}
static uint16_t fake_in16(void *context, uint16_t port) {
    fake_pci *f = (fake_pci *)context;
    uint16_t offset;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    offset = (uint16_t)(f->address & 0xFCu);
    return (uint16_t)(f->config[offset / 4u] & 0xFFFFu);
}
static void fake_out16(void *context, uint16_t port, uint16_t value) {
    fake_pci *f = (fake_pci *)context;
    uint16_t offset;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    offset = (uint16_t)(f->address & 0xFCu);
    f->config[offset / 4u] =
        (f->config[offset / 4u] & UINT32_C(0xFFFF0000)) | value;
}
static void fake_lock(void *context) {
    fake_pci *f = (fake_pci *)context;
    assert(f->lock_depth == 0u);
    f->lock_depth = 1u;
}
static void fake_unlock(void *context) {
    fake_pci *f = (fake_pci *)context;
    assert(f->lock_depth == 1u);
    f->lock_depth = 0u;
}
static void initialize(fake_pci *f) {
    unsigned int i;
    *f = (fake_pci){0};
    f->config[1] = NUS_PCI_COMMAND_IO_SPACE |
                   NUS_PCI_COMMAND_MEMORY_SPACE |
                   NUS_PCI_COMMAND_BUS_MASTER;
    f->config[4] = UINT32_C(0xFEBF0000); /* BAR0: 32-bit memory, 8 KiB */
    f->config[5] = UINT32_C(0x0000C001); /* BAR1: I/O, 256 bytes */
    f->config[6] = UINT32_C(0x34500004); /* BAR2: 64-bit memory, 16 KiB */
    f->config[7] = UINT32_C(0x00000012); /* BAR3: upper dword */
    f->config[8] = 0u;                   /* BAR4: unimplemented */
    f->config[9] = UINT32_C(0x00080002); /* BAR5: below-1-MiB memory, 64 KiB */
    f->masks[0] = UINT32_C(0xFFFFE000);
    f->masks[1] = UINT32_C(0xFFFFFF01);
    f->masks[2] = UINT32_C(0xFFFFC004);
    f->masks[3] = UINT32_MAX;
    f->masks[4] = 0u;
    f->masks[5] = UINT32_C(0x000F0002);
    for (i = 0u; i < NUS_PCI_CONFIG_BAR_COUNT; ++i)
        f->probing[i] = 0u;
}
int main(void) {
    fake_pci fake;
    nus_pci_io io;
    nus_pci_io16 io16;
    nus_pci_cf8cfc pci;
    uint64_t sizes[NUS_PCI_CONFIG_BAR_COUNT];
    initialize(&fake);
    io.context = &fake; io.in32 = fake_in32; io.out32 = fake_out32;
    io.lock = fake_lock; io.unlock = fake_unlock;
    io16.context = &fake; io16.in16 = fake_in16; io16.out16 = fake_out16;
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 0u) == 0);

    assert(nus_pci_cf8cfc_probe_bar_sizes(
        &pci, &io16, 0u, 2u, 0u, 0u, sizes) == 0);
    assert(sizes[0] == UINT64_C(0x2000));
    assert(sizes[1] == UINT64_C(0x100));
    assert(sizes[2] == UINT64_C(0x4000));
    assert(sizes[3] == 0u); /* upper dword of BAR2 */
    assert(sizes[4] == 0u); /* unimplemented BAR */
    assert(sizes[5] == UINT64_C(0x10000));
    assert(fake.config[4] == UINT32_C(0xFEBF0000));
    assert(fake.config[5] == UINT32_C(0x0000C001));
    assert(fake.config[6] == UINT32_C(0x34500004));
    assert(fake.config[7] == UINT32_C(0x00000012));
    assert((fake.config[1] & NUS_PCI_COMMAND_IO_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert(fake.lock_depth == 0u);

    /* I/O BAR sizing mask must keep reserved bit 1 clear. */
    initialize(&fake);
    fake.masks[1] = UINT32_C(0xFFFFFF03);
    assert(nus_pci_cf8cfc_probe_bar_sizes(
        &pci, &io16, 0u, 2u, 0u, 0u, sizes) == -5);
    assert(fake.config[5] == UINT32_C(0x0000C001));
    assert(sizes[0] == 0u && sizes[1] == 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_IO_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert(fake.lock_depth == 0u);

    /* A programmed I/O BAR with reserved bit 1 set is rejected pre-probe. */
    initialize(&fake);
    fake.config[5] = UINT32_C(0x0000C003);
    assert(nus_pci_cf8cfc_probe_bar_sizes(
        &pci, &io16, 0u, 2u, 0u, 0u, sizes) == -5);
    assert(fake.config[5] == UINT32_C(0x0000C003));
    assert(sizes[0] == 0u && sizes[1] == 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_IO_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert(fake.lock_depth == 0u);

    /* Invalid non-power-of-two masks are rejected after BAR restoration. */
    fake.masks[0] = UINT32_C(0xFFFFE100);
    assert(nus_pci_cf8cfc_probe_bar_sizes(
        &pci, &io16, 0u, 2u, 0u, 0u, sizes) == -7);
    assert(fake.config[4] == UINT32_C(0xFEBF0000));
    assert((fake.config[1] & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert(fake.lock_depth == 0u);

    /* Below-1-MiB BAR sizing must reject reserved bits in the mask. */
    initialize(&fake);
    fake.masks[5] = UINT32_C(0xF00F0002);
    assert(nus_pci_cf8cfc_probe_bar_sizes(
        &pci, &io16, 0u, 2u, 0u, 0u, sizes) == -5);
    assert(fake.config[9] == UINT32_C(0x00080002));
    assert((fake.config[1] & NUS_PCI_COMMAND_IO_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert(fake.lock_depth == 0u);

    /* A programmed below-1-MiB BAR cannot carry address bits above bit 19. */
    initialize(&fake);
    fake.config[9] = UINT32_C(0xF0080002);
    assert(nus_pci_cf8cfc_probe_bar_sizes(
        &pci, &io16, 0u, 2u, 0u, 0u, sizes) == -5);
    assert(fake.config[9] == UINT32_C(0xF0080002));
    assert((fake.config[1] & NUS_PCI_COMMAND_IO_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((fake.config[1] & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert(fake.lock_depth == 0u);

    puts("[LULUS] Phase 656/657 PCI BAR sizing, reserved-bit validation and restoration");
    return 0;
}
