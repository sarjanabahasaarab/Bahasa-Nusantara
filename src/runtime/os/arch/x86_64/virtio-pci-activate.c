#include "virtio-pci-activate.h"
#include <stddef.h>
#include <stdint.h>
static int prerequisites_valid(
    const nus_virtio_pci_activation_prerequisites *p) {
    return p != NULL &&
        p->device_identified == 1u &&
        p->common_config_mapped == 1u &&
        p->features_negotiated == 1u &&
        p->dma_buffers_ready == 1u &&
        p->pci_memory_space_enabled == 1u &&
        p->pci_bus_master_enabled == 1u &&
        p->completion_path_ready == 1u;
}
int nus_virtio_pci_activate_queue_zero(
    const nus_virtio_pci_common_io *common,
    const nus_virtio_pci_activation_prerequisites *prerequisites,
    uint16_t queue_size,
    uint64_t descriptor_address,
    uint64_t available_address,
    uint64_t used_address,
    nus_virtio_pci_queue_config *configured_queue,
    uint8_t *verified_status) {
    nus_virtio_pci_queue_config queue;
    nus_virtio_pci_driver_ready ready;
    int rc;
    if (configured_queue == NULL || verified_status == NULL) return -1;
    configured_queue->queue_index = 0u;
    configured_queue->queue_size = 0u;
    configured_queue->descriptor_address = 0u;
    configured_queue->available_address = 0u;
    configured_queue->used_address = 0u;
    configured_queue->notify_offset = 0u;
    *verified_status = 0u;
    if (common == NULL ||
        common->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH ||
        common->read == NULL || common->write == NULL) return -2;
    if (!prerequisites_valid(prerequisites)) return -3;
    rc = nus_virtio_pci_configure_queue(
        common, 0u, queue_size, descriptor_address, available_address,
        used_address, &queue);
    if (rc != 0) return -10 + rc;
    ready.device_identified = 1u;
    ready.common_config_mapped = 1u;
    ready.features_negotiated = 1u;
    ready.dma_buffers_ready = 1u;
    ready.queues_configured = 1u;
    ready.pci_memory_space_enabled = 1u;
    ready.pci_bus_master_enabled = 1u;
    ready.completion_path_ready = 1u;
    ready.configured_queue_count = 1u;
    rc = nus_virtio_pci_set_driver_ok(common, &ready, verified_status);
    if (rc != 0) return -30 + rc;
    *configured_queue = queue;
    return 0;
}
