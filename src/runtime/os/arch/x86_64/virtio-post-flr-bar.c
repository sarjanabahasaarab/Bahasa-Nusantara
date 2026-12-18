#include "virtio-post-flr-bar.h"

int nus_pci_cf8cfc_verify_post_flr_memory_bar(
    nus_pci_cf8cfc *pci, uint8_t bus, uint8_t device, uint8_t function,
    uint16_t expected_vendor_id, uint16_t expected_device_id,
    uint8_t bar_index, nus_pci_post_flr_memory_bar *result) {
    nus_pci_post_flr_memory_bar snapshot;
    int status;

    if (result == 0) return -1;
    result->device.vendor_id = 0u;
    result->device.device_id = 0u;
    result->device.command = 0u;
    result->device.revision_id = 0u;
    result->device.class_code = 0u;
    result->device.subclass = 0u;
    result->device.programming_interface = 0u;
    result->device.header_type = 0u;
    result->bar.physical_base = 0u;
    result->bar.assigned = 0u;
    result->bar.is_io = 0u;
    result->bar.is_64bit = 0u;
    result->bar.prefetchable = 0u;
    result->bar_index = 0u;

    status = nus_pci_cf8cfc_verify_post_flr(
        pci, bus, device, function, expected_vendor_id, expected_device_id,
        &snapshot.device);
    if (status != 0) return -1;

    status = nus_pci_cf8cfc_read_bar(
        pci, bus, device, function, snapshot.device.header_type,
        bar_index, &snapshot.bar);
    if (status != 0) return -2;
    if (snapshot.bar.is_io != 0u) return -3;
    if (snapshot.bar.assigned != 1u) return -4;

    snapshot.bar_index = bar_index;
    *result = snapshot;
    return 0;
}
