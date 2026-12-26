#include "virtio-block-pci-bind.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int overlaps(const void *a, size_t a_size,
                    const void *b, size_t b_size) {
    uintptr_t aa = (uintptr_t)a;
    uintptr_t bb = (uintptr_t)b;
    if (a == NULL || b == NULL || a_size == 0u || b_size == 0u ||
        a_size > UINTPTR_MAX - aa || b_size > UINTPTR_MAX - bb)
        return 1;
    return aa < bb + b_size && bb < aa + a_size;
}

static void clear_binding(nus_virtio_blk_pci_binding *binding) {
    if (binding == NULL) return;
    memset(binding, 0, sizeof(*binding));
}

int nus_virtio_blk_pci_bind_mapped(
    const nus_virtio_pci_capability_set *capabilities,
    const nus_pci_bar_resource bars[NUS_PCI_BAR_COUNT],
    nus_mmio_map_fn map_mmio,
    void *map_context,
    const nus_virtio_pci_notify_platform *notify_platform,
    nus_virtio_blk_pci_binding *binding) {
    const nus_virtio_pci_capability *notify_capability = NULL;
    uint8_t i;
    int result;

    if (binding == NULL) return -1;
    if (binding->initialized == 1u) return -7;
    if (capabilities == NULL || bars == NULL || map_mmio == NULL ||
        notify_platform == NULL) {
        clear_binding(binding);
        return -2;
    }
    if (overlaps(binding, sizeof(*binding), capabilities,
                 sizeof(*capabilities)) ||
        overlaps(binding, sizeof(*binding), bars,
                 sizeof(nus_pci_bar_resource) * NUS_PCI_BAR_COUNT) ||
        overlaps(binding, sizeof(*binding), notify_platform,
                 sizeof(*notify_platform))) return -3;

    clear_binding(binding);
    if (capabilities->vendor_id != NUS_VIRTIO_PCI_VENDOR_ID ||
        capabilities->device_id != NUS_VIRTIO_BLK_PCI_DEVICE_ID ||
        capabilities->count > NUS_VIRTIO_PCI_MAX_CAPABILITIES) return -4;

    for (i = 0u; i < capabilities->count; ++i) {
        const nus_virtio_pci_capability *entry = &capabilities->entries[i];
        if (entry->cfg_type == NUS_VIRTIO_PCI_CAP_NOTIFY) {
            if (notify_capability != NULL) return -5;
            notify_capability = entry;
        }
    }
    if (notify_capability == NULL ||
        notify_capability->has_notify_multiplier != 1u ||
        notify_capability->length < 2u) return -6;

    result = nus_virtio_blk_map_config_capabilities(
        capabilities, bars, map_mmio, map_context,
        &binding->config_regions, &binding->mapped_config,
        &binding->config_io);
    if (result != 0) {
        clear_binding(binding);
        return -10 + result;
    }

    result = nus_virtio_pci_map_capability(
        notify_capability, bars, map_mmio, map_context,
        &binding->notify_region);
    if (result != 0) {
        clear_binding(binding);
        return -20 + result;
    }

    result = nus_virtio_pci_common_bind_mapped(
        &binding->config_regions.common, &binding->common_io);
    if (result != 0) {
        clear_binding(binding);
        return -30 + result;
    }

    result = nus_virtio_pci_notify_bind_mapped_region(
        notify_capability, &binding->notify_region, notify_platform,
        &binding->notify_binding, &binding->notify_io);
    if (result != 0) {
        clear_binding(binding);
        return -40 + result;
    }

    binding->initialized = 1u;
    return 0;
}
