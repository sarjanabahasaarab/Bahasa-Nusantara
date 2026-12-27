#include "virtio-block-pci-decode.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t address;
    uint32_t identity;
    uint16_t command;
    unsigned writes16;
    unsigned locks;
    unsigned unlocks;
} fake_pci;

static uint32_t in32(void *ctx, uint16_t port) {
    fake_pci *f = (fake_pci *)ctx;
    if (port == NUS_PCI_CONFIG_ADDRESS_PORT) return f->address;
    if (port == NUS_PCI_CONFIG_DATA_PORT) {
        if ((f->address & 0xFCu) == 0u) return f->identity;
        if ((f->address & 0xFCu) == NUS_PCI_COMMAND_OFFSET)
            return f->command;
    }
    return 0u;
}
static void out32(void *ctx, uint16_t port, uint32_t value) {
    fake_pci *f = (fake_pci *)ctx;
    if (port == NUS_PCI_CONFIG_ADDRESS_PORT) f->address = value;
}
static uint16_t in16(void *ctx, uint16_t port) {
    fake_pci *f = (fake_pci *)ctx;
    (void)port;
    return f->command;
}
static void out16(void *ctx, uint16_t port, uint16_t value) {
    fake_pci *f = (fake_pci *)ctx;
    (void)port;
    f->command = value;
    ++f->writes16;
}
static void lock(void *ctx) { ++((fake_pci *)ctx)->locks; }
static void unlock(void *ctx) { ++((fake_pci *)ctx)->unlocks; }
static int cfg_read(void *ctx, uint32_t off, uint8_t width, uint64_t *v) {
    (void)ctx; (void)off; (void)width; (void)v; return 0;
}
static int cfg_write(void *ctx, uint32_t off, uint8_t width, uint64_t v) {
    (void)ctx; (void)off; (void)width; (void)v; return 0;
}
static int notify_write(void *ctx, uint32_t off, uint8_t width, uint64_t v) {
    (void)ctx; (void)off; (void)width; (void)v; return 0;
}
static int barrier(void *ctx) { (void)ctx; return 0; }

int main(void) {
    fake_pci fake;
    nus_pci_io io;
    nus_pci_io16 io16;
    nus_pci_cf8cfc pci;
    nus_virtio_blk_pci_mmio_owner owner;
    nus_virtio_blk_pci_binding binding;
    volatile uint8_t common[64], device_cfg[8], notify[8];

    memset(&fake, 0, sizeof(fake));
    fake.identity = (uint32_t)NUS_VIRTIO_PCI_VENDOR_ID |
                    ((uint32_t)NUS_VIRTIO_BLK_PCI_DEVICE_ID << 16);
    fake.command = 0x0001u; /* preserve I/O enable; MSE and BME initially clear */
    io = (nus_pci_io){&fake, in32, out32, lock, unlock};
    io16 = (nus_pci_io16){&fake, in16, out16};
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    memset(&owner, 0, sizeof(owner));
    memset(&binding, 0, sizeof(binding));
    owner.initialized = 1u;
    owner.mapped_mask = 1u;
    binding.initialized = 1u;
    binding.config_regions.common.virtual_address = common;
    binding.config_regions.common.length = sizeof(common);
    binding.config_regions.device.virtual_address = device_cfg;
    binding.config_regions.device.length = sizeof(device_cfg);
    binding.notify_region.virtual_address = notify;
    binding.notify_region.length = sizeof(notify);
    binding.common_io.length = sizeof(common);
    binding.common_io.read = cfg_read;
    binding.common_io.write = cfg_write;
    binding.common_io.context = &binding;
    binding.config_io.common_length = sizeof(common);
    binding.config_io.device_length = sizeof(device_cfg);
    binding.config_io.read_common = cfg_read;
    binding.config_io.read_device = cfg_read;
    binding.config_io.context = &binding;
    binding.notify_io.length = sizeof(notify);
    binding.notify_io.offset_multiplier = 4u;
    binding.notify_io.write = notify_write;
    binding.notify_io.write_barrier = barrier;
    binding.notify_io.context = &binding;

    assert(nus_virtio_blk_enable_memory_decode(
        &pci, &io16, 0u, 3u, 0u, &owner, &binding) ==
        NUS_VIRTIO_PCI_DECODE_OK);
    assert((fake.command & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((fake.command & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert((fake.command & NUS_PCI_COMMAND_IO_SPACE) != 0u);
    assert(fake.writes16 == 1u);
    assert(fake.locks == 2u && fake.unlocks == 2u);

    /* A missing persistent mapping must be rejected before PCI config writes. */
    owner.faulted = 1u;
    assert(nus_virtio_blk_enable_memory_decode(
        &pci, &io16, 0u, 3u, 0u, &owner, &binding) ==
        NUS_VIRTIO_PCI_DECODE_MAPPING);
    assert(fake.writes16 == 1u);

    /* Identity mismatch must not change command bits. */
    owner.faulted = 0u;
    fake.identity = 0x12348086u;
    assert(nus_virtio_blk_enable_memory_decode(
        &pci, &io16, 0u, 3u, 0u, &owner, &binding) ==
        NUS_VIRTIO_PCI_DECODE_IDENTITY);
    assert(fake.writes16 == 1u);
    puts("[LULUS] Phase 679 guarded PCI Memory Space enable; Bus Master remains disabled.");
    return 0;
}
