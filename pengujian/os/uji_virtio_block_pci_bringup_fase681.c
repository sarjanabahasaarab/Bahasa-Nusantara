#include "virtio-block-pci-bringup.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FEATURE_FLUSH (UINT64_C(1) << 9)

typedef struct {
    uint32_t address, identity;
    uint16_t command;
    unsigned command_writes;
} fake_pci;
typedef struct {
    uint8_t status;
    uint32_t device_select, driver_select;
    uint32_t device_features[2], driver_features[2];
} fake_virtio;

static uint32_t pci_in32(void *ctx, uint16_t port) {
    fake_pci *p = ctx;
    if (port == NUS_PCI_CONFIG_DATA_PORT) {
        if ((p->address & 0xFCu) == 0u) return p->identity;
        if ((p->address & 0xFCu) == NUS_PCI_COMMAND_OFFSET) return p->command;
    }
    return 0u;
}
static void pci_out32(void *ctx, uint16_t port, uint32_t value) {
    fake_pci *p = ctx;
    if (port == NUS_PCI_CONFIG_ADDRESS_PORT) p->address = value;
}
static uint16_t pci_in16(void *ctx, uint16_t port) {
    (void)port; return ((fake_pci *)ctx)->command;
}
static void pci_out16(void *ctx, uint16_t port, uint16_t value) {
    fake_pci *p = ctx; p->command = value; ++p->command_writes;
}
static void pci_lock(void *ctx) { (void)ctx; }
static void pci_unlock(void *ctx) { (void)ctx; }

static int virtio_read(void *ctx, uint32_t offset, uint8_t width, uint64_t *value) {
    fake_virtio *v = ctx;
    if (!value) return -1;
    if (offset == 20u && width == 1u) { *value = v->status; return 0; }
    if (offset == 4u && width == 4u) {
        *value = v->device_features[v->device_select & 1u]; return 0;
    }
    if (offset == 12u && width == 4u) {
        *value = v->driver_features[v->driver_select & 1u]; return 0;
    }
    return -1;
}
static int virtio_write(void *ctx, uint32_t offset, uint8_t width, uint64_t value) {
    fake_virtio *v = ctx;
    if (offset == 20u && width == 1u) { v->status = (uint8_t)value; return 0; }
    if (offset == 0u && width == 4u) { v->device_select = (uint32_t)value; return 0; }
    if (offset == 8u && width == 4u) { v->driver_select = (uint32_t)value; return 0; }
    if (offset == 12u && width == 4u) {
        v->driver_features[v->driver_select & 1u] = (uint32_t)value; return 0;
    }
    return -1;
}
static int cfg_read(void *ctx, uint32_t off, uint8_t width, uint64_t *v) {
    return virtio_read(ctx, off, width, v);
}
static int cfg_write(void *ctx, uint32_t off, uint8_t width, uint64_t v) {
    return virtio_write(ctx, off, width, v);
}
static int notify_write(void *ctx, uint32_t off, uint8_t width, uint64_t v) {
    (void)ctx; (void)off; (void)width; (void)v; return 0;
}
static int barrier(void *ctx) { (void)ctx; return 0; }

int main(void) {
    fake_pci fp = {0};
    fake_virtio fv = {0};
    nus_pci_io io = {&fp, pci_in32, pci_out32, pci_lock, pci_unlock};
    nus_pci_io16 io16 = {&fp, pci_in16, pci_out16};
    nus_pci_cf8cfc pci;
    nus_virtio_blk_pci_mmio_owner owner = {0};
    nus_virtio_blk_pci_binding binding = {0};
    nus_virtio_blk_bringup_report report;
    volatile uint8_t common_mmio[64], device_mmio[8], notify_mmio[8];

    fp.identity = (uint32_t)NUS_VIRTIO_PCI_VENDOR_ID |
                  ((uint32_t)NUS_VIRTIO_BLK_PCI_DEVICE_ID << 16);
    fp.command = NUS_PCI_COMMAND_IO_SPACE;
    fv.device_features[0] = (uint32_t)FEATURE_FLUSH;
    assert(nus_pci_cf8cfc_init(&pci, &io, 0u, 255u) == 0);

    owner.initialized = 1u;
    owner.mapped_mask = 1u;
    binding.initialized = 1u;
    binding.config_regions.common.virtual_address = common_mmio;
    binding.config_regions.device.virtual_address = device_mmio;
    binding.notify_region.virtual_address = notify_mmio;
    binding.common_io = (nus_virtio_pci_common_io){
        64u, virtio_read, virtio_write, &fv
    };
    binding.common_io.length = 64u;
    binding.config_io.common_length = 64u;
    binding.config_io.device_length = 8u;
    binding.config_io.read_common = cfg_read;
    binding.config_io.read_device = cfg_read;
    binding.config_io.context = &fv;
    binding.notify_io.length = 8u;
    binding.notify_io.offset_multiplier = 4u;
    binding.notify_io.write = notify_write;
    binding.notify_io.write_barrier = barrier;
    binding.notify_io.context = &fv;

    assert(nus_virtio_blk_pci_bringup(
        &pci, &io16, 0u, 3u, 0u, &owner, &binding, 1u, 8u,
        FEATURE_FLUSH, FEATURE_FLUSH, &report) == NUS_VIRTIO_BLK_BRINGUP_OK);
    assert(report.decode_status == NUS_VIRTIO_PCI_DECODE_OK);
    assert(report.startup.reset_verified == 1u);
    assert(report.startup.driver_handshake_verified == 1u);
    assert(report.startup.features_verified == 1u);
    assert(report.startup.accepted_features == FEATURE_FLUSH);
    assert((fv.status & 0x0Bu) == 0x0Bu);
    assert((fv.status & NUS_VIRTIO_STATUS_DRIVER_OK) == 0u);
    assert((fp.command & NUS_PCI_COMMAND_MEMORY_SPACE) != 0u);
    assert((fp.command & NUS_PCI_COMMAND_BUS_MASTER) == 0u);
    assert(fp.command_writes == 1u);

    /* A non-quiesced device is rejected before any further PCI write/reset. */
    assert(nus_virtio_blk_pci_bringup(
        &pci, &io16, 0u, 3u, 0u, &owner, &binding, 0u, 8u,
        FEATURE_FLUSH, FEATURE_FLUSH, &report) ==
        NUS_VIRTIO_BLK_BRINGUP_INVALID);
    assert(fp.command_writes == 1u);
    puts("[LULUS] Phase 681 PCI decode -> VirtIO reset/handshake/feature negotiation; BME and DRIVER_OK remain clear.");
    return 0;
}
