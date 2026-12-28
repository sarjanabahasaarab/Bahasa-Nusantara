#include "virtio-block-activate.h"
#include "virtio-pci-features.h"
#include <stddef.h>
#include <stdint.h>

#define COMMON_QUEUE_SELECT 22u
#define COMMON_QUEUE_SIZE 24u
#define COMMON_QUEUE_ENABLE 28u
#define COMMON_QUEUE_NOTIFY_OFF 30u
#define COMMON_QUEUE_DESC 32u
#define COMMON_QUEUE_AVAIL 40u
#define COMMON_QUEUE_USED 48u
#define COMMON_DEVICE_STATUS 20u

static int read_reg(const nus_virtio_pci_common_io *io, uint32_t off,
                    uint8_t width, uint64_t *value) {
    if (!io || !value || !io->read || off > io->length ||
        width > io->length - off) return -1;
    *value = 0u;
    return io->read(io->context, off, width, value) == 0 ? 0 : -1;
}
static int write_reg(const nus_virtio_pci_common_io *io, uint32_t off,
                     uint8_t width, uint64_t value) {
    if (!io || !io->write || off > io->length ||
        width > io->length - off) return -1;
    return io->write(io->context, off, width, value) == 0 ? 0 : -1;
}
static int same_buffer(const nus_dma_buffer *a, const nus_dma_buffer *b) {
    return a && b && a->physical_address == b->physical_address &&
        a->virtual_address == b->virtual_address && a->length == b->length &&
        a->allocator_token == b->allocator_token;
}
static int queue_matches_device(const nus_virtio_pci_common_io *io,
                                const nus_virtio_blk_dma_resources *r) {
    uint64_t v = 0u;
    if (write_reg(io, COMMON_QUEUE_SELECT, 2u,
                  r->queue_config.queue_index) != 0) return 0;
    if (read_reg(io, COMMON_QUEUE_SIZE, 2u, &v) != 0 ||
        v != r->queue_config.queue_size) return 0;
    if (read_reg(io, COMMON_QUEUE_ENABLE, 2u, &v) != 0 || v != 1u) return 0;
    if (read_reg(io, COMMON_QUEUE_NOTIFY_OFF, 2u, &v) != 0 ||
        v != r->queue_config.notify_offset) return 0;
    if (read_reg(io, COMMON_QUEUE_DESC, 8u, &v) != 0 ||
        v != r->queue_config.descriptor_address) return 0;
    if (read_reg(io, COMMON_QUEUE_AVAIL, 8u, &v) != 0 ||
        v != r->queue_config.available_address) return 0;
    if (read_reg(io, COMMON_QUEUE_USED, 8u, &v) != 0 ||
        v != r->queue_config.used_address) return 0;
    return 1;
}
static void fail_closed(nus_virtio_blk_dma_resources *r,
                        nus_virtio_blk_block_device *a,
                        nus_virtio_blk_activate_report *report) {
    if (r) r->state = NUS_VIRTIO_BLK_DMA_RESOURCES_FAULTED;
    if (a) a->state = NUS_VIRTIO_BLK_DEVICE_FAULTED;
    if (report) report->recovery_required = 1u;
}

nus_virtio_blk_activate_result nus_virtio_blk_device_activate(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_virtio_blk_pci_mmio_owner *owner,
    const nus_virtio_blk_pci_binding *binding,
    nus_virtio_blk_dma_resources *r,
    nus_virtio_blk_block_device *a,
    nus_virtio_blk_activate_report *report) {
    uint32_t identity = 0u;
    uint64_t raw_status = 0u;
    uint8_t status;
    nus_pci_dma_ready ready = {0u, 0u, 0u, 0u};

    if (!report) return NUS_VIRTIO_BLK_ACTIVATE_INVALID;
    *report = (nus_virtio_blk_activate_report){0};
    if (!pci || !io16 || !owner || !binding || !r || !a ||
        bus < pci->bus_first || bus > pci->bus_last ||
        device > 31u || function > 7u)
        return NUS_VIRTIO_BLK_ACTIVATE_INVALID;

    if (nus_pci_cf8cfc_read32(pci, bus, device, function, 0u, &identity) != 0 ||
        (uint16_t)identity != NUS_VIRTIO_PCI_VENDOR_ID ||
        (uint16_t)(identity >> 16) != NUS_VIRTIO_BLK_PCI_DEVICE_ID)
        return NUS_VIRTIO_BLK_ACTIVATE_PCI;
    report->pci_identity_verified = 1u;

    if (owner->initialized != 1u || owner->faulted != 0u ||
        owner->mapped_mask == 0u || binding->initialized != 1u ||
        binding->config_regions.common.virtual_address == 0 ||
        binding->config_regions.device.virtual_address == 0 ||
        binding->notify_region.virtual_address == 0 ||
        binding->common_io.read == 0 || binding->common_io.write == 0 ||
        binding->notify_io.write == 0 ||
        binding->notify_io.write_barrier == 0 ||
        a->common.read != binding->common_io.read ||
        a->common.write != binding->common_io.write ||
        a->common.context != binding->common_io.context ||
        a->common.length != binding->common_io.length ||
        a->notify.write != binding->notify_io.write ||
        a->notify.context != binding->notify_io.context ||
        a->notify.length != binding->notify_io.length ||
        a->notify.offset_multiplier != binding->notify_io.offset_multiplier)
        return NUS_VIRTIO_BLK_ACTIVATE_BINDING;
    report->mmio_binding_verified = 1u;

    if (nus_virtio_blk_dma_resources_validate(r) != 1 ||
        a->state != NUS_VIRTIO_BLK_DEVICE_READY ||
        a->queue != &r->queue || a->pool != &r->descriptor_pool ||
        r->queue_config.queue_index != 0u || r->queue.outstanding != 0u ||
        a->request.submitted != 0u ||
        a->completion_slot.request != &a->request ||
        a->completion_slot.status_memory != &a->status_memory ||
        a->read_clock == 0 || a->yield == 0 || a->timeout_ticks == 0u ||
        a->capacity_sectors == 0u ||
        a->sync_ops.sync_for_device == 0 || a->sync_ops.sync_for_cpu == 0 ||
        !same_buffer(&a->queue_memory, &r->queue_memory) ||
        !same_buffer(&a->header_memory, &r->header_memory) ||
        !same_buffer(&a->data_memory, &r->data_memory) ||
        !same_buffer(&a->status_memory, &r->status_memory) ||
        a->queue_config.queue_index != r->queue_config.queue_index ||
        a->queue_config.queue_size != r->queue_config.queue_size ||
        a->queue_config.descriptor_address != r->queue_config.descriptor_address ||
        a->queue_config.available_address != r->queue_config.available_address ||
        a->queue_config.used_address != r->queue_config.used_address)
        return NUS_VIRTIO_BLK_ACTIVATE_RESOURCES;
    report->dma_resources_verified = 1u;

    if (!queue_matches_device(&binding->common_io, r))
        return NUS_VIRTIO_BLK_ACTIVATE_QUEUE;
    report->queue_readback_verified = 1u;

    if (read_reg(&binding->common_io, COMMON_DEVICE_STATUS, 1u,
                 &raw_status) != 0 || raw_status > UINT8_MAX)
        return NUS_VIRTIO_BLK_ACTIVATE_STATUS;
    status = (uint8_t)raw_status;
    if ((status & (NUS_VIRTIO_STATUS_ACKNOWLEDGE |
                   NUS_VIRTIO_STATUS_DRIVER |
                   NUS_VIRTIO_STATUS_FEATURES_OK)) !=
                  (NUS_VIRTIO_STATUS_ACKNOWLEDGE |
                   NUS_VIRTIO_STATUS_DRIVER |
                   NUS_VIRTIO_STATUS_FEATURES_OK) ||
        (status & (NUS_VIRTIO_STATUS_DRIVER_OK |
                   NUS_VIRTIO_STATUS_FAILED |
                   NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET)) != 0u)
        return NUS_VIRTIO_BLK_ACTIVATE_STATUS;
    report->features_ok_verified = 1u;

    ready.device_identified = 1u;
    ready.memory_bar_mapped = 1u;
    ready.dma_buffers_ready = 1u;
    ready.queues_configured = 1u;
    if (nus_pci_cf8cfc_enable_bus_master(
            pci, io16, bus, device, function, &ready) != 0)
        return NUS_VIRTIO_BLK_ACTIVATE_BUS_MASTER;
    report->bus_master_enabled = 1u;

    if (write_reg(&binding->common_io, COMMON_DEVICE_STATUS, 1u,
                  (uint8_t)(status | NUS_VIRTIO_STATUS_DRIVER_OK)) != 0 ||
        read_reg(&binding->common_io, COMMON_DEVICE_STATUS, 1u,
                 &raw_status) != 0 ||
        raw_status != (uint8_t)(status | NUS_VIRTIO_STATUS_DRIVER_OK)) {
        (void)nus_pci_cf8cfc_disable_bus_master(
            pci, io16, bus, device, function);
        fail_closed(r, a, report);
        return NUS_VIRTIO_BLK_ACTIVATE_DRIVER_OK;
    }
    report->driver_ok_verified = 1u;
    return NUS_VIRTIO_BLK_ACTIVATE_OK;
}
