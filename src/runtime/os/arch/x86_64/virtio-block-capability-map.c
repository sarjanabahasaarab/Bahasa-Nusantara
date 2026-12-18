#include "virtio-block-capability-map.h"

#include <stddef.h>

static void clear_region(nus_virtio_mmio_region *region) {
    if (region == NULL) return;
    region->physical_address = 0u;
    region->length = 0u;
    region->virtual_address = NULL;
}

static void clear_outputs(nus_virtio_blk_capability_regions *regions,
                          nus_virtio_blk_mapped_config *mapped,
                          nus_virtio_blk_config_io *io) {
    if (regions != NULL) {
        clear_region(&regions->common);
        clear_region(&regions->device);
    }
    if (mapped != NULL) {
        mapped->common = NULL;
        mapped->device = NULL;
    }
    if (io != NULL) {
        io->common_length = 0u;
        io->device_length = 0u;
        io->read_common = NULL;
        io->read_device = NULL;
        io->context = NULL;
    }
}

int nus_virtio_blk_map_config_capabilities(
    const nus_virtio_pci_capability_set *capabilities,
    const nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT],
    nus_mmio_map_fn map_mmio,
    void *map_context,
    nus_virtio_blk_capability_regions *regions,
    nus_virtio_blk_mapped_config *mapped,
    nus_virtio_blk_config_io *io) {
    const nus_virtio_pci_capability *common = NULL;
    const nus_virtio_pci_capability *device = NULL;
    uint8_t i;

    /* Never leave stale MMIO pointers or callbacks after a failed bind. */
    clear_outputs(regions, mapped, io);
    if (capabilities == NULL || bars == NULL || map_mmio == NULL ||
        regions == NULL || mapped == NULL || io == NULL) return -1;
    if (capabilities->vendor_id != NUS_VIRTIO_PCI_VENDOR_ID ||
        capabilities->device_id < 0x1040u ||
        capabilities->device_id > 0x107Fu ||
        capabilities->count > NUS_VIRTIO_PCI_MAX_CAPABILITIES) return -2;

    for (i = 0u; i < capabilities->count; ++i) {
        const nus_virtio_pci_capability *entry = &capabilities->entries[i];
        if (entry->cfg_type == NUS_VIRTIO_PCI_CAP_COMMON) {
            if (common != NULL) return -3;
            common = entry;
        } else if (entry->cfg_type == NUS_VIRTIO_PCI_CAP_DEVICE) {
            if (device != NULL) return -4;
            device = entry;
        }
    }
    if (common == NULL || device == NULL) return -5;
    if (common->length < 56u || device->length < 8u) return -6;

    if (nus_virtio_pci_map_capability(common, bars, map_mmio, map_context,
                                      &regions->common) != 0) {
        clear_outputs(regions, mapped, io);
        return -7;
    }
    if (nus_virtio_pci_map_capability(device, bars, map_mmio, map_context,
                                      &regions->device) != 0) {
        clear_outputs(regions, mapped, io);
        return -8;
    }
    if (nus_virtio_blk_config_bind_mapped_regions(
            &regions->common, &regions->device, mapped, io) != 0) {
        clear_outputs(regions, mapped, io);
        return -9;
    }
    return 0;
}
