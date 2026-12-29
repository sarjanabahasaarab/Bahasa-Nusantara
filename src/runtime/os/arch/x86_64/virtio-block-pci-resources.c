#include "virtio-block-pci-resources.h"
#include "pci-config.h"
#include "freestanding/string.h"
#include <stddef.h>

static void clear_report(nus_virtio_blk_pci_resources_report *report) {
    unsigned char *bytes = (unsigned char *)report;
    size_t i;
    for (i = 0u; i < sizeof(*report); ++i) bytes[i] = 0u;
}

static int find_capabilities(
    const nus_virtio_pci_capability_set *set,
    const nus_virtio_pci_capability **common,
    const nus_virtio_pci_capability **device,
    const nus_virtio_pci_capability **notify) {
    uint8_t i;
    *common = 0; *device = 0; *notify = 0;
    if (set->count > NUS_VIRTIO_PCI_MAX_CAPABILITIES) return -1;
    for (i = 0u; i < set->count; ++i) {
        const nus_virtio_pci_capability *cap = &set->entries[i];
        const nus_virtio_pci_capability **slot = 0;
        if (cap->cfg_type == NUS_VIRTIO_PCI_CAP_COMMON) slot = common;
        else if (cap->cfg_type == NUS_VIRTIO_PCI_CAP_DEVICE) slot = device;
        else if (cap->cfg_type == NUS_VIRTIO_PCI_CAP_NOTIFY) slot = notify;
        else continue;
        if (*slot != 0) return -1;
        *slot = cap;
    }
    if (*common == 0 || *device == 0 || *notify == 0 ||
        (*common)->length < 56u || (*device)->length < 8u ||
        (*notify)->length < 2u || (*notify)->has_notify_multiplier != 1u ||
        (*notify)->notify_multiplier == 0u)
        return -1;
    return 0;
}

nus_virtio_blk_pci_resources_result nus_virtio_blk_pci_probe_resources(
    nus_pci_cf8cfc *pci,
    const nus_pci_io16 *io16,
    const nus_virtio_blk_pci_candidate *candidate,
    uint8_t device_quiesced,
    nus_virtio_blk_pci_resources_report *report) {
    const nus_virtio_pci_capability *common, *device, *notify;
    nus_pci_bar_info bars[NUS_PCI_CONFIG_BAR_COUNT];
    uint32_t identity = 0u, command = 0u;
    uint8_t upper_mask = 0u, i;
    if (report == 0) return NUS_VIRTIO_BLK_PCI_RESOURCES_INVALID;
    clear_report(report);
    report->bar_probe_status = -1;
    if (pci == 0 || io16 == 0 || candidate == 0 ||
        candidate->device > 31u || candidate->function > 7u ||
        candidate->header_type > 1u)
        return NUS_VIRTIO_BLK_PCI_RESOURCES_INVALID;
    if (device_quiesced != 1u)
        return NUS_VIRTIO_BLK_PCI_RESOURCES_NOT_QUIESCED;
    if (candidate->capabilities.vendor_id != NUS_VIRTIO_PCI_VENDOR_ID ||
        candidate->capabilities.device_id != NUS_VIRTIO_BLK_PCI_DEVICE_ID ||
        nus_pci_cf8cfc_read32(pci,candidate->bus,candidate->device,
            candidate->function,0u,&identity)!=0 ||
        (uint16_t)identity != NUS_VIRTIO_PCI_VENDOR_ID ||
        (uint16_t)(identity>>16) != NUS_VIRTIO_BLK_PCI_DEVICE_ID)
        return NUS_VIRTIO_BLK_PCI_RESOURCES_IDENTITY;
    if (find_capabilities(&candidate->capabilities,&common,&device,&notify)!=0)
        return NUS_VIRTIO_BLK_PCI_RESOURCES_CAPABILITIES;

    report->bar_probe_status = nus_pci_cf8cfc_probe_bar_sizes(
        pci,io16,candidate->bus,candidate->device,candidate->function,
        candidate->header_type,report->trusted_bar_sizes);
    if (report->bar_probe_status != 0)
        return NUS_VIRTIO_BLK_PCI_RESOURCES_BAR_PROBE;

    for (i=0u;i<NUS_PCI_CONFIG_BAR_COUNT;++i) {
        if (nus_pci_cf8cfc_read_bar(pci,candidate->bus,candidate->device,
                candidate->function,candidate->header_type,i,&bars[i])!=0)
            memset(&bars[i],0,sizeof(bars[i]));
        if (bars[i].is_64bit != 0u) {
            if (i+1u>=NUS_PCI_CONFIG_BAR_COUNT)
                return NUS_VIRTIO_BLK_PCI_RESOURCES_BAR_LAYOUT;
            upper_mask=(uint8_t)(upper_mask|(uint8_t)(1u<<(i+1u)));
        }
    }

    {
        const nus_virtio_pci_capability *required[3]={common,device,notify};
        for (i=0u;i<3u;++i) {
            const nus_virtio_pci_capability *cap=required[i];
            uint8_t bar=cap->bar;
            uint64_t size;
            if (bar>=NUS_PCI_CONFIG_BAR_COUNT ||
                (upper_mask&(uint8_t)(1u<<bar))!=0u)
                return NUS_VIRTIO_BLK_PCI_RESOURCES_BAR_LAYOUT;
            size=report->trusted_bar_sizes[bar];
            if (bars[bar].assigned!=1u || bars[bar].is_io!=0u ||
                size<4096u || (size&4095u)!=0u)
                return NUS_VIRTIO_BLK_PCI_RESOURCES_BAR_LAYOUT;
            if ((uint64_t)cap->offset>size ||
                (uint64_t)cap->length>size-(uint64_t)cap->offset)
                return NUS_VIRTIO_BLK_PCI_RESOURCES_CAPABILITY_RANGE;
            report->referenced_bar_mask=(uint8_t)(
                report->referenced_bar_mask|(uint8_t)(1u<<bar));
        }
    }
    if (nus_pci_cf8cfc_read32(pci,candidate->bus,candidate->device,
            candidate->function,NUS_PCI_COMMAND_OFFSET,&command)!=0 ||
        (command&NUS_PCI_COMMAND_BUS_MASTER)!=0u)
        return NUS_VIRTIO_BLK_PCI_RESOURCES_BUS_MASTER;
    report->bus_master_left_disabled=1u;
    report->validated=1u;
    return NUS_VIRTIO_BLK_PCI_RESOURCES_OK;
}
