#include "virtio-pci-common.h"

#include <stddef.h>
#include <stdint.h>

#define VIRTIO_COMMON_QUEUE_SELECT       22u
#define VIRTIO_COMMON_QUEUE_SIZE         24u
#define VIRTIO_COMMON_QUEUE_ENABLE       28u
#define VIRTIO_COMMON_QUEUE_NOTIFY_OFF   30u
#define VIRTIO_COMMON_QUEUE_DESC         32u
#define VIRTIO_COMMON_QUEUE_AVAIL        40u
#define VIRTIO_COMMON_QUEUE_USED         48u

static int valid_access(const nus_virtio_pci_common_io *common,
                        uint32_t offset, uint8_t width) {
    if (common == NULL || common->read == NULL || common->write == NULL)
        return 0;
    if (width != 1u && width != 2u && width != 4u && width != 8u)
        return 0;
    if ((offset & (uint32_t)(width - 1u)) != 0u) return 0;
    if (offset > common->length || (uint32_t)width > common->length - offset)
        return 0;
    return 1;
}

static int read16(const nus_virtio_pci_common_io *common,
                  uint32_t offset, uint16_t *value) {
    uint64_t raw = 0u;
    if (value == NULL || !valid_access(common, offset, 2u)) return -1;
    if (common->read(common->context, offset, 2u, &raw) != 0 ||
        raw > UINT16_MAX) return -2;
    *value = (uint16_t)raw;
    return 0;
}

static int read64(const nus_virtio_pci_common_io *common,
                  uint32_t offset, uint64_t *value) {
    uint64_t raw = 0u;
    if (value == NULL || !valid_access(common, offset, 8u)) return -1;
    if (common->read(common->context, offset, 8u, &raw) != 0) return -2;
    *value = raw;
    return 0;
}

static int write16(const nus_virtio_pci_common_io *common,
                   uint32_t offset, uint16_t value) {
    if (!valid_access(common, offset, 2u)) return -1;
    return common->write(common->context, offset, 2u, value) == 0 ? 0 : -2;
}

static int write64(const nus_virtio_pci_common_io *common,
                   uint32_t offset, uint64_t value) {
    if (!valid_access(common, offset, 8u)) return -1;
    return common->write(common->context, offset, 8u, value) == 0 ? 0 : -2;
}

static int power_of_two(uint16_t value) {
    return value != 0u && (value & (uint16_t)(value - 1u)) == 0u;
}

int nus_virtio_pci_configure_queue(const nus_virtio_pci_common_io *common,
                                   uint16_t queue_index,
                                   uint16_t requested_size,
                                   uint64_t descriptor_address,
                                   uint64_t available_address,
                                   uint64_t used_address,
                                   nus_virtio_pci_queue_config *result) {
    uint16_t maximum = 0u;
    uint16_t enabled = 0u;
    uint16_t notify_offset = 0u;
    uint16_t verified_size = 0u;
    uint16_t verified_enabled = 0u;
    uint64_t verified_descriptor = 0u;
    uint64_t verified_available = 0u;
    uint64_t verified_used = 0u;

    if (result == NULL) return -1;
    result->queue_index = 0u;
    result->queue_size = 0u;
    result->descriptor_address = 0u;
    result->available_address = 0u;
    result->used_address = 0u;
    result->notify_offset = 0u;

    if (common == NULL || common->length < NUS_VIRTIO_PCI_COMMON_MIN_LENGTH ||
        common->read == NULL || common->write == NULL) return -2;
    if (!power_of_two(requested_size)) return -3;
    if ((descriptor_address & 15u) != 0u ||
        (available_address & 1u) != 0u ||
        (used_address & 3u) != 0u) return -4;
    if (descriptor_address == 0u || available_address == 0u ||
        used_address == 0u) return -4;

    if (write16(common, VIRTIO_COMMON_QUEUE_SELECT, queue_index) != 0)
        return -5;
    if (read16(common, VIRTIO_COMMON_QUEUE_ENABLE, &enabled) != 0 ||
        enabled != 0u) return -6;
    if (read16(common, VIRTIO_COMMON_QUEUE_SIZE, &maximum) != 0 ||
        maximum == 0u || requested_size > maximum) return -7;
    if (read16(common, VIRTIO_COMMON_QUEUE_NOTIFY_OFF, &notify_offset) != 0)
        return -8;

    if (write16(common, VIRTIO_COMMON_QUEUE_SIZE, requested_size) != 0 ||
        write64(common, VIRTIO_COMMON_QUEUE_DESC, descriptor_address) != 0 ||
        write64(common, VIRTIO_COMMON_QUEUE_AVAIL, available_address) != 0 ||
        write64(common, VIRTIO_COMMON_QUEUE_USED, used_address) != 0)
        return -9;

    /* Enable is deliberately the final configuration write. */
    if (write16(common, VIRTIO_COMMON_QUEUE_ENABLE, 1u) != 0) return -10;

    /*
     * Never report a queue as configured from writes alone. Read back every
     * programmed field and the enable bit before exposing its addresses.
     */
    if (read16(common, VIRTIO_COMMON_QUEUE_SIZE, &verified_size) != 0 ||
        read64(common, VIRTIO_COMMON_QUEUE_DESC, &verified_descriptor) != 0 ||
        read64(common, VIRTIO_COMMON_QUEUE_AVAIL, &verified_available) != 0 ||
        read64(common, VIRTIO_COMMON_QUEUE_USED, &verified_used) != 0 ||
        read16(common, VIRTIO_COMMON_QUEUE_ENABLE, &verified_enabled) != 0)
        return -11;
    if (verified_size != requested_size ||
        verified_descriptor != descriptor_address ||
        verified_available != available_address ||
        verified_used != used_address || verified_enabled != 1u)
        return -12;

    result->queue_index = queue_index;
    result->queue_size = requested_size;
    result->descriptor_address = descriptor_address;
    result->available_address = available_address;
    result->used_address = used_address;
    result->notify_offset = notify_offset;
    return 0;
}
