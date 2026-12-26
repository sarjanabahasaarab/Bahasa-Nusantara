#include "../../src/runtime/os/arch/x86_64/virtio-block-pci-discovery.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_pci {
    uint32_t address;
    uint32_t config[64];
    uint32_t reads;
    uint32_t writes;
    uint32_t locks;
    uint32_t unlocks;
} fake_pci;

static uint32_t in32(void *opaque, uint16_t port) {
    fake_pci *fake = (fake_pci *)opaque;
    uint8_t bus = (uint8_t)(fake->address >> 16);
    uint8_t device = (uint8_t)((fake->address >> 11) & 31u);
    uint8_t function = (uint8_t)((fake->address >> 8) & 7u);
    uint8_t index = (uint8_t)((fake->address & 0xFCu) >> 2);
    ++fake->reads;
    assert(port == NUS_PCI_CONFIG_DATA_PORT);
    if (bus == 0u && device == 2u && function == 0u) {
        if (index == 0u) return 0x56781234u;
        if (index == 3u) return 0x00800000u;
        return 0u;
    }
    if (bus == 0u && device == 2u && function == 1u)
        return fake->config[index];
    if (bus == 0u && (device == 4u || device == 6u) &&
        function == 0u) {
        if (index == 0u) return 0x10421AF4u;
        if (index == 1u) return 0x00100000u;
        if (index == 3u) return 0u;
        if (index == 13u) return 0x00000040u;
        if (index >= 16u) {
            if (device == 6u) return fake->config[index];
            if (device == 4u && index == 16u) return 0x00000009u;
        }
        return 0u;
    }
    return 0xFFFFFFFFu;
}

static void out32(void *opaque, uint16_t port, uint32_t value) {
    fake_pci *fake = (fake_pci *)opaque;
    assert(port == NUS_PCI_CONFIG_ADDRESS_PORT);
    fake->address = value;
    ++fake->writes;
}
static void lock_pci(void *opaque) { ++((fake_pci *)opaque)->locks; }
static void unlock_pci(void *opaque) { ++((fake_pci *)opaque)->unlocks; }

static void put_byte(fake_pci *fake, uint8_t offset, uint8_t value) {
    uint8_t shift = (uint8_t)((offset & 3u) * 8u);
    uint32_t mask = 0xFFu << shift;
    fake->config[offset >> 2] =
        (fake->config[offset >> 2] & ~mask) | ((uint32_t)value << shift);
}
static void put_u32(fake_pci *fake, uint8_t offset, uint32_t value) {
    fake->config[offset >> 2] = value;
}

int main(void) {
    fake_pci fake;
    nus_pci_io io;
    nus_pci_cf8cfc pci;
    nus_virtio_blk_pci_candidate found[2];
    uint16_t count = 0u;
    uint16_t malformed = 0u;

    memset(&fake, 0, sizeof(fake));
    memset(&io, 0, sizeof(io));
    io.context = &fake;
    io.in32 = in32;
    io.out32 = out32;
    io.lock = lock_pci;
    io.unlock = unlock_pci;
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 0u) == 0);

    /* Function 1 of device 2 is a modern VirtIO Block function. */
    put_u32(&fake, 0x00u, 0x10421AF4u);
    put_u32(&fake, 0x04u, 0x00100000u);
    put_byte(&fake, 0x34u, 0x40u);
    put_byte(&fake, 0x40u, 0x09u);
    put_byte(&fake, 0x41u, 0x50u);
    put_byte(&fake, 0x42u, 16u);
    put_byte(&fake, 0x43u, NUS_VIRTIO_PCI_CAP_COMMON);
    put_byte(&fake, 0x44u, 0u);
    put_u32(&fake, 0x48u, 0x100u);
    put_u32(&fake, 0x4Cu, 56u);
    put_byte(&fake, 0x50u, 0x09u);
    put_byte(&fake, 0x51u, 0x64u);
    put_byte(&fake, 0x52u, 20u);
    put_byte(&fake, 0x53u, NUS_VIRTIO_PCI_CAP_NOTIFY);
    put_byte(&fake, 0x54u, 0u);
    put_u32(&fake, 0x58u, 0x200u);
    put_u32(&fake, 0x5Cu, 64u);
    put_u32(&fake, 0x60u, 4u);
    put_byte(&fake, 0x64u, 0x09u);
    put_byte(&fake, 0x65u, 0u);
    put_byte(&fake, 0x66u, 16u);
    put_byte(&fake, 0x67u, NUS_VIRTIO_PCI_CAP_DEVICE);
    put_byte(&fake, 0x68u, 1u);
    put_u32(&fake, 0x6Cu, 0x300u);
    put_u32(&fake, 0x70u, 8u);

    /* Device 2 function 0 is multifunction, function 1 is discovered. */
    /* Device 4 is malformed; device 6 is a second valid single-function disk. */
    assert(nus_virtio_blk_pci_discover(&pci, found, 2u,
                                       &count, &malformed) == -3);
    assert(count == 2u);
    assert(malformed == 1u);
    assert(found[0].bus == 0u && found[0].device == 2u &&
           found[0].function == 1u);
    assert(found[0].capabilities.count == 3u);
    assert(found[1].bus == 0u && found[1].device == 6u &&
           found[1].function == 0u);
    assert(found[0].capabilities.entries[0].cfg_type ==
           NUS_VIRTIO_PCI_CAP_COMMON);
    assert(found[0].capabilities.entries[1].cfg_type ==
           NUS_VIRTIO_PCI_CAP_NOTIFY);
    assert(found[0].capabilities.entries[2].cfg_type ==
           NUS_VIRTIO_PCI_CAP_DEVICE);
    assert((fake.writes == fake.reads) && fake.locks == fake.unlocks);

    /* Capacity is explicit: never write past the caller's array. */
    assert(nus_virtio_blk_pci_discover(&pci, found, 1u,
                                       &count, &malformed) == -2);
    assert(count == 2u && malformed == 1u);
    assert(nus_virtio_blk_pci_discover(&pci, found, 0u,
                                       &count, &malformed) == -1);

    puts("[LULUS] Phase 646: read-only VirtIO Block PCI discovery.");
    return 0;
}
