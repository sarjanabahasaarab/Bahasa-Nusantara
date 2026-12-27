#include "../../src/runtime/os/arch/x86_64/pci-config.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_pci {
    uint32_t address;
    uint32_t bars[6];
    unsigned reads, writes, locks, unlocks;
} fake_pci;

static uint32_t fake_in32(void *context, uint16_t port) {
    fake_pci *f = (fake_pci *)context;
    uint8_t index;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    ++f->reads;
    index = (uint8_t)((f->address & 0xFCu) - 0x10u) / 4u;
    if ((f->address & 0xFCu) < 0x10u || index >= 6u) return 0u;
    return f->bars[index];
}
static void fake_out32(void *context, uint16_t port, uint32_t value) {
    fake_pci *f = (fake_pci *)context;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    ++f->writes;
    f->address = value;
}
static void fake_lock(void *context) { ++((fake_pci *)context)->locks; }
static void fake_unlock(void *context) { ++((fake_pci *)context)->unlocks; }

int main(void) {
    fake_pci fake = {0};
    nus_pci_io io = {&fake, fake_in32, fake_out32, fake_lock, fake_unlock};
    nus_pci_cf8cfc pci;
    nus_pci_bar_info info;
    unsigned reads_before;

    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    /* 32-bit prefetchable memory BAR. */
    fake.bars[0] = 0xFEBF0008u;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 0u, &info) == 0);
    assert(info.physical_base == 0xFEBF0000ull);
    assert(info.assigned == 1u && info.is_io == 0u);
    assert(info.is_64bit == 0u && info.prefetchable == 1u);

    /* I/O BAR. */
    fake.bars[1] = 0x0000C001u;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 1u, &info) == 0);
    assert(info.physical_base == 0xC000ull);
    assert(info.assigned == 1u && info.is_io == 1u);
    fake.bars[1] = 0x0000C003u;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 1u, &info) == -9);
    assert(info.physical_base == 0u && info.assigned == 0u &&
           info.is_io == 0u);

    /* 64-bit BAR consumes the next slot and combines both halves. */
    fake.bars[2] = 0x00004004u;
    fake.bars[3] = 0x00000012u;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 2u, &info) == 0);
    assert(info.physical_base == 0x0000001200004000ull);
    assert(info.is_64bit == 1u && info.is_io == 0u);

    /* Bridge header exposes only two BAR slots. */
    reads_before = fake.reads;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 1u, 2u, &info) == -3);
    assert(fake.reads == reads_before);

    /* The high half of a 64-bit BAR is not independently addressable. */
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 3u, &info) == -7);

    /* Below-1MiB memory BAR and reserved memory BAR encoding. */
    fake.bars[4] = 0x000AB002u;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 4u, &info) == 0);
    assert(info.physical_base == 0x000AB000ull && info.is_io == 0u);
    fake.bars[4] = 0x00000006u;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 4u, &info) == -5);
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 2u, 0u, &info) == -2);

    /* A 64-bit BAR cannot start in the final available slot. */
    fake.bars[5] = 0x00000004u;
    assert(nus_pci_cf8cfc_read_bar(&pci, 0u, 2u, 0u, 0u, 5u, &info) == -6);

    assert(fake.writes == fake.reads);
    assert(fake.locks == fake.unlocks);
    puts("Phase 542 PCI BAR read-only inspection: PASS");
    return 0;
}
