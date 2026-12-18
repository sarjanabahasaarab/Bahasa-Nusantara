#include "virtio-pci-mapped-common.h"

#include <stddef.h>
#include <stdint.h>

static int valid(const nus_virtio_mmio_region *region,
                 uint32_t offset, uint8_t width) {
    uintptr_t address;
    if (region == NULL || region->virtual_address == NULL ||
        region->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH) return 0;
    if (width != 1u && width != 2u && width != 4u && width != 8u) return 0;
    if ((offset & (uint32_t)(width - 1u)) != 0u ||
        offset > region->length || (uint32_t)width > region->length - offset)
        return 0;
    address = (uintptr_t)region->virtual_address + (uintptr_t)offset;
    if ((address & (uintptr_t)(width - 1u)) != 0u) return 0;
    return 1;
}

static int mapped_read(void *opaque, uint32_t offset, uint8_t width,
                       uint64_t *value) {
    const nus_virtio_mmio_region *region =
        (const nus_virtio_mmio_region *)opaque;
    volatile uint8_t *base;
    if (value == NULL || !valid(region, offset, width)) return -1;
    base = region->virtual_address + offset;
    switch (width) {
        case 1u: *value = *(volatile uint8_t *)base; break;
        case 2u: *value = *(volatile uint16_t *)(void *)base; break;
        case 4u: *value = *(volatile uint32_t *)(void *)base; break;
        case 8u: *value = *(volatile uint64_t *)(void *)base; break;
        default: return -2;
    }
    return 0;
}

static int mapped_write(void *opaque, uint32_t offset, uint8_t width,
                        uint64_t value) {
    const nus_virtio_mmio_region *region =
        (const nus_virtio_mmio_region *)opaque;
    volatile uint8_t *base;
    if (!valid(region, offset, width)) return -1;
    base = region->virtual_address + offset;
    switch (width) {
        case 1u:
            if (value > UINT8_MAX) return -2;
            *(volatile uint8_t *)base = (uint8_t)value;
            break;
        case 2u:
            if (value > UINT16_MAX) return -2;
            *(volatile uint16_t *)(void *)base = (uint16_t)value;
            break;
        case 4u:
            if (value > UINT32_MAX) return -2;
            *(volatile uint32_t *)(void *)base = (uint32_t)value;
            break;
        case 8u:
            *(volatile uint64_t *)(void *)base = value;
            break;
        default: return -3;
    }
    return 0;
}

int nus_virtio_pci_common_bind_mapped(
    const nus_virtio_mmio_region *region,
    nus_virtio_pci_common_io *common) {
    if (common == NULL) return -1;
    common->length = 0u;
    common->read = NULL;
    common->write = NULL;
    common->context = NULL;
    if (region == NULL || region->virtual_address == NULL ||
        region->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH) return -2;
    if (((uintptr_t)region->virtual_address & (uintptr_t)7u) != 0u)
        return -3;
    common->length = region->length;
    common->read = mapped_read;
    common->write = mapped_write;
    common->context = (void *)region;
    return 0;
}
