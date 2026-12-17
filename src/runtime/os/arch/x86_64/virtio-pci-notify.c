#include "virtio-pci-notify.h"

#include <stdint.h>

int nus_virtio_pci_notify_queue(const nus_virtio_notify_io *notify,
                                const nus_virtio_pci_queue_config *queue) {
    uint32_t doorbell_offset;
    uint32_t multiplier;

    if (notify == 0 || queue == 0) return -1;
    if (notify->write == 0 || notify->write_barrier == 0) return -2;
    if (notify->length < 2u || queue->queue_size == 0u ||
        queue->queue_index == UINT16_MAX) return -3;

    multiplier = notify->offset_multiplier;
    if (queue->notify_offset != 0u &&
        multiplier > UINT32_MAX / (uint32_t)queue->notify_offset)
        return -4;

    doorbell_offset = (uint32_t)queue->notify_offset * multiplier;
    if ((doorbell_offset & 1u) != 0u || doorbell_offset > notify->length ||
        2u > notify->length - doorbell_offset)
        return -5;

    /* Publish queue/ring writes before notifying the device. */
    if (notify->write_barrier(notify->context) != 0) return -6;
    if (notify->write(notify->context, doorbell_offset, 2u,
                      queue->queue_index) != 0) return -7;
    return 0;
}
