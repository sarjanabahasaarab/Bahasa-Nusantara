#include "virtio-block-pci-bringup.h"

nus_virtio_blk_bringup_result nus_virtio_blk_pci_bringup(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_virtio_blk_pci_mmio_owner *owner,
    const nus_virtio_blk_pci_binding *binding,
    uint8_t device_quiesced, uint32_t reset_poll_limit,
    uint64_t driver_features, uint64_t required_features,
    nus_virtio_blk_bringup_report *report) {
    if (report == 0) return NUS_VIRTIO_BLK_BRINGUP_INVALID;
    report->decode_status = NUS_VIRTIO_PCI_DECODE_INVALID;
    report->negotiation_status = -1;
    report->startup.reset_verified = 0u;
    report->startup.driver_handshake_verified = 0u;
    report->startup.features_verified = 0u;
    report->startup.final_status = 0u;
    report->startup.accepted_features = 0u;
    if (pci == 0 || io16 == 0 || owner == 0 || binding == 0 ||
        device_quiesced != 1u || reset_poll_limit == 0u)
        return NUS_VIRTIO_BLK_BRINGUP_INVALID;

    report->decode_status = nus_virtio_blk_enable_memory_decode(
        pci, io16, bus, device, function, owner, binding);
    if (report->decode_status != NUS_VIRTIO_PCI_DECODE_OK)
        return NUS_VIRTIO_BLK_BRINGUP_DECODE;

    report->negotiation_status = nus_virtio_pci_startup_negotiate(
        &binding->common_io, device_quiesced, reset_poll_limit,
        driver_features, required_features, &report->startup);
    if (report->negotiation_status != 0)
        return NUS_VIRTIO_BLK_BRINGUP_NEGOTIATION;
    return NUS_VIRTIO_BLK_BRINGUP_OK;
}
