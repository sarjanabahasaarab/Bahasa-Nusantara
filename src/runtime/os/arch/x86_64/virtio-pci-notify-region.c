#include "virtio-pci-notify-region.h"

#include <stddef.h>
#include <stdint.h>

typedef struct nus_notify_region_context {
    const nus_virtio_mmio_region *region;
    const nus_virtio_pci_notify_platform *platform;
} nus_notify_region_context;

static int notify_region_write(void *opaque, uint32_t offset,
                               uint8_t width, uint64_t value) {
    nus_notify_region_context *context = (nus_notify_region_context *)opaque;

    if (context == NULL || context->region == NULL ||
        context->platform == NULL || context->platform->write16 == NULL)
        return -1;
    if (width != 2u || (offset & 1u) != 0u ||
        offset > context->region->length ||
        2u > context->region->length - offset || value > UINT16_MAX)
        return -2;

    return context->platform->write16(context->platform->context,
                                      context->region->virtual_address,
                                      offset, (uint16_t)value);
}

static int notify_region_barrier(void *opaque) {
    nus_notify_region_context *context = (nus_notify_region_context *)opaque;

    if (context == NULL || context->platform == NULL ||
        context->platform->write_barrier == NULL)
        return -1;
    return context->platform->write_barrier(context->platform->context);
}

int nus_virtio_pci_notify_mapped_queue(
    const nus_virtio_pci_capability *capability,
    const nus_virtio_mmio_region *region,
    const nus_virtio_pci_notify_platform *platform,
    const nus_virtio_pci_queue_config *queue) {
    nus_notify_region_context context;
    nus_virtio_notify_io notify;

    if (capability == NULL || region == NULL || platform == NULL ||
        queue == NULL)
        return -1;
    if (capability->cfg_type != NUS_VIRTIO_PCI_CAP_NOTIFY ||
        capability->has_notify_multiplier != 1u)
        return -2;
    if (region->virtual_address == NULL || capability->length < 2u ||
        region->length != capability->length)
        return -3;
    if (platform->write16 == NULL || platform->write_barrier == NULL)
        return -4;

    context.region = region;
    context.platform = platform;

    notify.length = region->length;
    notify.offset_multiplier = capability->notify_multiplier;
    notify.write = notify_region_write;
    notify.write_barrier = notify_region_barrier;
    notify.context = &context;

    return nus_virtio_pci_notify_queue(&notify, queue);
}
