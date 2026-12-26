#include "virtio-pci-notify-region.h"

#include <stddef.h>
#include <string.h>
#include <stdint.h>

static int ranges_overlap(
    const void *first, size_t first_bytes,
    const void *second, size_t second_bytes) {
    uintptr_t a = (uintptr_t)first;
    uintptr_t b = (uintptr_t)second;
    if (first == NULL || second == NULL || first_bytes == 0u ||
        second_bytes == 0u || first_bytes > UINTPTR_MAX - a ||
        second_bytes > UINTPTR_MAX - b)
        return 1;
    return a < b + second_bytes && b < a + first_bytes;
}

static int notify_region_write(void *opaque, uint32_t offset,
                               uint8_t width, uint64_t value) {
    nus_virtio_pci_notify_binding *binding =
        (nus_virtio_pci_notify_binding *)opaque;

    if (binding == NULL || binding->region == NULL ||
        binding->write16 == NULL)
        return -1;
    if (width != 2u || (offset & 1u) != 0u ||
        offset > binding->region->length ||
        2u > binding->region->length - offset || value > UINT16_MAX)
        return -2;

    return binding->write16(binding->platform_context,
                            binding->region->virtual_address,
                            offset, (uint16_t)value);
}

static int notify_region_barrier(void *opaque) {
    nus_virtio_pci_notify_binding *binding =
        (nus_virtio_pci_notify_binding *)opaque;

    if (binding == NULL || binding->write_barrier == NULL)
        return -1;
    return binding->write_barrier(binding->platform_context);
}

int nus_virtio_pci_notify_bind_mapped_region(
    const nus_virtio_pci_capability *capability,
    const nus_virtio_mmio_region *region,
    const nus_virtio_pci_notify_platform *platform,
    nus_virtio_pci_notify_binding *binding_out,
    nus_virtio_notify_io *notify_out) {
    nus_virtio_pci_notify_binding candidate_binding;
    nus_virtio_notify_io candidate_notify;

    if (binding_out == NULL || notify_out == NULL ||
        capability == NULL || region == NULL || platform == NULL)
        return -1;
    if (ranges_overlap(binding_out, sizeof(*binding_out),
                       notify_out, sizeof(*notify_out)) ||
        ranges_overlap(binding_out, sizeof(*binding_out),
                       capability, sizeof(*capability)) ||
        ranges_overlap(binding_out, sizeof(*binding_out),
                       region, sizeof(*region)) ||
        ranges_overlap(binding_out, sizeof(*binding_out),
                       platform, sizeof(*platform)) ||
        ranges_overlap(notify_out, sizeof(*notify_out),
                       capability, sizeof(*capability)) ||
        ranges_overlap(notify_out, sizeof(*notify_out),
                       region, sizeof(*region)) ||
        ranges_overlap(notify_out, sizeof(*notify_out),
                       platform, sizeof(*platform)) ||
        ranges_overlap(binding_out, sizeof(*binding_out),
                       (const void *)region->virtual_address,
                       region->length) ||
        ranges_overlap(notify_out, sizeof(*notify_out),
                       (const void *)region->virtual_address,
                       region->length))
        return -1;

    memset(binding_out, 0, sizeof(*binding_out));
    memset(notify_out, 0, sizeof(*notify_out));
    if (capability->cfg_type != NUS_VIRTIO_PCI_CAP_NOTIFY ||
        capability->has_notify_multiplier != 1u)
        return -2;
    if (region->virtual_address == NULL || capability->length < 2u ||
        region->length != capability->length)
        return -3;
    if (platform->write16 == NULL || platform->write_barrier == NULL)
        return -4;

    candidate_binding.region = region;
    candidate_binding.write16 = platform->write16;
    candidate_binding.write_barrier = platform->write_barrier;
    candidate_binding.platform_context = platform->context;

    candidate_notify.length = region->length;
    candidate_notify.offset_multiplier = capability->notify_multiplier;
    candidate_notify.write = notify_region_write;
    candidate_notify.write_barrier = notify_region_barrier;
    candidate_notify.context = binding_out;

    *binding_out = candidate_binding;
    *notify_out = candidate_notify;
    return 0;
}

int nus_virtio_pci_notify_mapped_queue(
    const nus_virtio_pci_capability *capability,
    const nus_virtio_mmio_region *region,
    const nus_virtio_pci_notify_platform *platform,
    const nus_virtio_pci_queue_config *queue) {
    nus_virtio_pci_notify_binding binding;
    nus_virtio_notify_io notify;

    int bound;
    if (queue == NULL)
        return -1;
    bound = nus_virtio_pci_notify_bind_mapped_region(
        capability, region, platform, &binding, &notify);
    if (bound != 0)
        return bound;
    return nus_virtio_pci_notify_queue(&notify, queue);
}
