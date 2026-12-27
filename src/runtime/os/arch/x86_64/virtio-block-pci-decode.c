#include "virtio-block-pci-decode.h"

nus_virtio_pci_decode_result nus_virtio_blk_enable_memory_decode(
    nus_pci_cf8cfc *pci, const nus_pci_io16 *io16,
    uint8_t bus, uint8_t device, uint8_t function,
    const nus_virtio_blk_pci_mmio_owner *owner,
    const nus_virtio_blk_pci_binding *binding) {
    uint32_t identity = 0u;
    if (pci == 0 || io16 == 0 || owner == 0 || binding == 0 ||
        device > 31u || function > 7u)
        return NUS_VIRTIO_PCI_DECODE_INVALID;
    if (nus_pci_cf8cfc_read32(pci, bus, device, function, 0u,
                              &identity) != 0 ||
        (uint16_t)identity != NUS_VIRTIO_PCI_VENDOR_ID ||
        (uint16_t)(identity >> 16) != NUS_VIRTIO_BLK_PCI_DEVICE_ID)
        return NUS_VIRTIO_PCI_DECODE_IDENTITY;
    if (owner->initialized != 1u || owner->faulted != 0u ||
        owner->mapped_mask == 0u || binding->initialized != 1u ||
        binding->config_regions.common.virtual_address == 0 ||
        binding->config_regions.device.virtual_address == 0 ||
        binding->notify_region.virtual_address == 0 ||
        binding->common_io.length < 56u ||
        binding->common_io.read == 0 || binding->common_io.write == 0 ||
        binding->common_io.context == 0 ||
        binding->config_io.common_length < 56u ||
        binding->config_io.device_length < 8u ||
        binding->config_io.read_common == 0 ||
        binding->config_io.read_device == 0 ||
        binding->config_io.context == 0 ||
        binding->notify_io.length == 0u ||
        binding->notify_io.offset_multiplier == 0u ||
        binding->notify_io.write == 0 ||
        binding->notify_io.write_barrier == 0 ||
        binding->notify_io.context == 0)
        return NUS_VIRTIO_PCI_DECODE_MAPPING;
    if (nus_pci_cf8cfc_enable_memory_space(pci, io16, bus, device,
                                          function) != 0)
        return NUS_VIRTIO_PCI_DECODE_ENABLE;
    return NUS_VIRTIO_PCI_DECODE_OK;
}
