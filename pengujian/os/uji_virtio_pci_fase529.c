#include "../../src/runtime/os/arch/x86_64/virtio-pci.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct config_image { uint8_t bytes[256]; } config_image;
static int read32(void *context, uint16_t offset, uint32_t *value) {
    config_image *image = (config_image *)context;
    if (offset > 252u || (offset & 3u) != 0u) return -1;
    *value = (uint32_t)image->bytes[offset] |
             ((uint32_t)image->bytes[offset + 1u] << 8) |
             ((uint32_t)image->bytes[offset + 2u] << 16) |
             ((uint32_t)image->bytes[offset + 3u] << 24);
    return 0;
}
static void put32(config_image *image, unsigned offset, uint32_t value) {
    image->bytes[offset] = (uint8_t)value;
    image->bytes[offset + 1u] = (uint8_t)(value >> 8);
    image->bytes[offset + 2u] = (uint8_t)(value >> 16);
    image->bytes[offset + 3u] = (uint8_t)(value >> 24);
}
static void set_cap(config_image *image, unsigned at, unsigned next,
                    unsigned length, unsigned type, unsigned bar,
                    uint32_t offset, uint32_t size, uint32_t multiplier) {
    image->bytes[at] = 0x09u;
    image->bytes[at + 1u] = (uint8_t)next;
    image->bytes[at + 2u] = (uint8_t)length;
    image->bytes[at + 3u] = (uint8_t)type;
    image->bytes[at + 4u] = (uint8_t)bar;
    put32(image, at + 8u, offset);
    put32(image, at + 12u, size);
    if (length >= 20u) put32(image, at + 16u, multiplier);
}
static void init(config_image *image) {
    memset(image, 0, sizeof(*image));
    put32(image, 0x04u, 0x00100000u); /* Status capabilities-list bit. */
}
int main(void) {
    config_image image;
    nus_virtio_pci_capability_set result;
    init(&image);
    set_cap(&image, 0x40u, 0x50u, 16u, 1u, 2u, 0x1000u, 56u, 0u);
    set_cap(&image, 0x50u, 0u, 20u, 2u, 2u, 0x2000u, 64u, 4u);
    assert(nus_virtio_pci_parse_capabilities(read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == 0);
    assert(result.count == 2u);
    assert(result.entries[0].cfg_type == 1u && result.entries[0].bar == 2u);
    assert(result.entries[0].offset == 0x1000u && result.entries[0].length == 56u);
    assert(result.entries[1].cfg_type == 2u && result.entries[1].notify_multiplier == 4u);
    assert(result.entries[1].has_notify_multiplier == 1u);

    /*
     * The optional PCI_CFG capability is not an MMIO BAR region. Firmware
     * may report a zero length or a non-BAR sentinel; it must not make the
     * required common/device/notify transport fail discovery.
     */
    init(&image);
    set_cap(&image, 0x40u, 0x50u, 16u, 1u, 2u, 0x1000u, 56u, 0u);
    set_cap(&image, 0x50u, 0x60u, 20u, 2u, 2u, 0x2000u, 64u, 4u);
    set_cap(&image, 0x60u, 0x70u, 16u, 4u, 2u, 0x3000u, 8u, 0u);
    set_cap(&image, 0x70u, 0u, 16u, 5u, 0xFFu, 0u, 0u, 0u);
    assert(nus_virtio_pci_parse_capabilities(
        read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == 0);
    assert(result.count == 4u);
    assert(result.entries[3].cfg_type == NUS_VIRTIO_PCI_CAP_PCI_CFG);
    assert(result.entries[3].bar == 0u && result.entries[3].offset == 0u && result.entries[3].length == 0u);

    /* MMIO capabilities still reject invalid BAR, empty and overflowing ranges. */
    init(&image);
    set_cap(&image, 0x40u, 0u, 16u, 1u, 6u, 0x1000u, 56u, 0u);
    assert(nus_virtio_pci_parse_capabilities(
        read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == -12);
    init(&image);
    set_cap(&image, 0x40u, 0u, 16u, 1u, 2u, 0x1000u, 0u, 0u);
    assert(nus_virtio_pci_parse_capabilities(
        read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == -16);
    init(&image);
    set_cap(&image, 0x40u, 0u, 16u, 1u, 2u, UINT32_MAX - 7u, 16u, 0u);
    assert(nus_virtio_pci_parse_capabilities(
        read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == -17);

    init(&image);
    set_cap(&image, 0x40u, 0x50u, 16u, 1u, 2u, 0x1000u, 56u, 0u);
    set_cap(&image, 0x50u, 0u, 20u, 2u, 2u, 0x2000u, 64u, 4u);
    assert(nus_virtio_pci_parse_capabilities(read32, &image, 0x1234u, 0x1042u, 0x40u, &result) == -2);
    image.bytes[0x51u] = 0x40u;
    assert(nus_virtio_pci_parse_capabilities(read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == -7);
    image.bytes[0x51u] = 0u;
    image.bytes[0x42u] = 8u;
    assert(nus_virtio_pci_parse_capabilities(read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == -10);

    /*
     * PCI_CFG is a mutable selector: reset values are not a mapped BAR region.
     * A zero length and unprogrammed BAR selector must not break read-only scan.
     */
    init(&image);
    set_cap(&image, 0x40u, 0u, 20u, 5u, 0xFFu, UINT32_MAX, 0u, 0u);
    assert(nus_virtio_pci_parse_capabilities(
        read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == 0);
    assert(result.count == 1u);
    assert(result.entries[0].cfg_type == 5u);
    assert(result.entries[0].bar == 0u);
    assert(result.entries[0].offset == 0u && result.entries[0].length == 0u);
    init(&image);
    set_cap(&image, 0x40u, 0u, 16u, 5u, 0u, 0u, 0u, 0u);
    assert(nus_virtio_pci_parse_capabilities(
        read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == 0);
    assert(result.count == 1u && result.entries[0].cfg_type == 5u);
    assert(result.entries[0].bar == 0u && result.entries[0].offset == 0u &&
           result.entries[0].length == 0u);

    /* A device must not advertise two regions of the same capability type. */
    init(&image);
    set_cap(&image, 0x40u, 0x50u, 16u, 1u, 2u, 0x1000u, 56u, 0u);
    set_cap(&image, 0x50u, 0u, 16u, 1u, 2u, 0x2000u, 56u, 0u);
    assert(nus_virtio_pci_parse_capabilities(
        read32, &image, 0x1AF4u, 0x1042u, 0x40u, &result) == -15);
    puts("[LULUS] Phase 529 VirtIO PCI capability parser");
    return 0;
}
