/* SPDX-License-Identifier: Apache-2.0 */
#include "virtio-block-pci-mmio-owner.h"

#include <stddef.h>
#include <stdint.h>

#define NUS_PCI_MMIO_OWNER_PAGE_SIZE UINT64_C(4096)

static void zero_bytes(void *memory, size_t length) {
    unsigned char *bytes = (unsigned char *)memory;
    size_t i;
    for (i = 0u; i < length; ++i) bytes[i] = 0u;
}

static int overlaps(const void *a, size_t a_size,
                    const void *b, size_t b_size) {
    uintptr_t aa = (uintptr_t)a;
    uintptr_t bb = (uintptr_t)b;
    if (a == NULL || b == NULL || a_size == 0u || b_size == 0u ||
        a_size > UINTPTR_MAX - aa || b_size > UINTPTR_MAX - bb)
        return 1;
    return aa < bb + b_size && bb < aa + a_size;
}

static int capability_layout(
    const nus_virtio_pci_capability_set *capabilities,
    uint8_t *required_mask,
    const nus_virtio_pci_capability **common_out,
    const nus_virtio_pci_capability **device_out,
    const nus_virtio_pci_capability **notify_out) {
    uint8_t i;
    const nus_virtio_pci_capability *common = NULL;
    const nus_virtio_pci_capability *device = NULL;
    const nus_virtio_pci_capability *notify = NULL;

    if (capabilities == NULL || required_mask == NULL ||
        common_out == NULL || device_out == NULL || notify_out == NULL)
        return -1;
    if (capabilities->vendor_id != NUS_VIRTIO_PCI_VENDOR_ID ||
        capabilities->device_id != 0x1042u ||
        capabilities->count > NUS_VIRTIO_PCI_MAX_CAPABILITIES)
        return -2;

    for (i = 0u; i < capabilities->count; ++i) {
        const nus_virtio_pci_capability *entry = &capabilities->entries[i];
        const nus_virtio_pci_capability **slot = NULL;

        if (entry->cfg_type == NUS_VIRTIO_PCI_CAP_COMMON) {
            slot = &common;
        } else if (entry->cfg_type == NUS_VIRTIO_PCI_CAP_DEVICE) {
            slot = &device;
        } else if (entry->cfg_type == NUS_VIRTIO_PCI_CAP_NOTIFY) {
            slot = &notify;
        } else {
            continue;
        }

        if (*slot != NULL || entry->bar >= NUS_PCI_BAR_COUNT ||
            entry->length == 0u)
            return -3;
        *slot = entry;
    }

    if (common == NULL || device == NULL || notify == NULL ||
        common->length < 56u || device->length < 8u ||
        notify->length < 2u || notify->has_notify_multiplier != 1u)
        return -4;

    *required_mask = 0u;
    for (i = 0u; i < capabilities->count; ++i) {
        const nus_virtio_pci_capability *entry = &capabilities->entries[i];
        if (entry->cfg_type == NUS_VIRTIO_PCI_CAP_COMMON ||
            entry->cfg_type == NUS_VIRTIO_PCI_CAP_DEVICE ||
            entry->cfg_type == NUS_VIRTIO_PCI_CAP_NOTIFY)
            *required_mask = (uint8_t)(*required_mask |
                                      (uint8_t)(1u << entry->bar));
    }
    *common_out = common;
    *device_out = device;
    *notify_out = notify;
    return 0;
}

static int validate_capability_bounds(
    const nus_virtio_pci_capability_set *capabilities,
    const uint64_t trusted_sizes[NUS_PCI_BAR_COUNT]) {
    uint8_t i;
    for (i = 0u; i < capabilities->count; ++i) {
        const nus_virtio_pci_capability *entry = &capabilities->entries[i];
        uint64_t size;
        if (entry->cfg_type != NUS_VIRTIO_PCI_CAP_COMMON &&
            entry->cfg_type != NUS_VIRTIO_PCI_CAP_DEVICE &&
            entry->cfg_type != NUS_VIRTIO_PCI_CAP_NOTIFY)
            continue;
        size = trusted_sizes[entry->bar];
        if (size == 0u || (uint64_t)entry->offset > size ||
            (uint64_t)entry->length > size - (uint64_t)entry->offset)
            return -1;
    }
    return 0;
}

static int destroy_mappings(nus_virtio_blk_pci_mmio_owner *owner) {
    uint8_t i;
    int failed = 0;

    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i) {
        uint8_t bit = (uint8_t)(1u << i);
        if ((owner->mapped_mask & bit) == 0u) continue;
        if (nus_pci_mmio_mapping_destroy(&owner->mappings[i]) != 0) {
            failed = 1;
            owner->faulted = 1u;
        } else {
            owner->mapped_mask = (uint8_t)(owner->mapped_mask &
                                            (uint8_t)~bit);
        }
    }

    if (failed != 0) return -1;
    zero_bytes(owner->bars, sizeof(owner->bars));
    owner->initialized = 0u;
    owner->faulted = 0u;
    return 0;
}

int nus_virtio_blk_pci_mmio_owner_init(
    nus_virtio_blk_pci_mmio_owner *owner,
    nus_pci_cf8cfc *pci,
    uint8_t bus, uint8_t device, uint8_t function, uint8_t header_type,
    const nus_virtio_pci_capability_set *capabilities,
    const uint64_t trusted_bar_sizes[NUS_PCI_BAR_COUNT],
    uint8_t physical_address_bits,
    const nus_pci_mmio_mapping_ops mapping_ops[NUS_PCI_BAR_COUNT]) {
    const nus_virtio_pci_capability *common = NULL;
    const nus_virtio_pci_capability *device_cap = NULL;
    const nus_virtio_pci_capability *notify = NULL;
    nus_pci_mmio_range ranges[NUS_PCI_BAR_COUNT];
    uint8_t required_mask = 0u;
    uint8_t i;
    int result;

    if (owner == NULL) return -1;
    if (owner->initialized != 0u || owner->mapped_mask != 0u ||
        owner->faulted != 0u) return -2;
    if (pci == NULL || capabilities == NULL || trusted_bar_sizes == NULL ||
        mapping_ops == NULL || physical_address_bits < 12u ||
        physical_address_bits > 52u || device > 31u || function > 7u)
        return -1;
    if (overlaps(owner, sizeof(*owner), capabilities,
                 sizeof(*capabilities)) ||
        overlaps(owner, sizeof(*owner), trusted_bar_sizes,
                 sizeof(uint64_t) * NUS_PCI_BAR_COUNT) ||
        overlaps(owner, sizeof(*owner), mapping_ops,
                 sizeof(nus_pci_mmio_mapping_ops) * NUS_PCI_BAR_COUNT) ||
        overlaps(owner, sizeof(*owner), pci, sizeof(*pci)))
        return -1;

    result = capability_layout(capabilities, &required_mask,
                               &common, &device_cap, &notify);
    if (result != 0) return -10 + result;
    if (validate_capability_bounds(capabilities, trusted_bar_sizes) != 0)
        return -15;

    (void)common;
    (void)device_cap;
    (void)notify;
    zero_bytes(owner->bars, sizeof(owner->bars));
    zero_bytes(ranges, sizeof(ranges));
    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i)
        nus_pci_mmio_mapping_init(&owner->mappings[i]);

    /* First pass: read and validate every referenced BAR before mapping any. */
    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i) {
        nus_pci_bar_info decoded;
        uint8_t bit = (uint8_t)(1u << i);
        uint64_t size = trusted_bar_sizes[i];

        if ((required_mask & bit) == 0u) continue;
        if (size < NUS_PCI_MMIO_OWNER_PAGE_SIZE ||
            (size & (NUS_PCI_MMIO_OWNER_PAGE_SIZE - 1u)) != 0u) {
            zero_bytes(owner->bars, sizeof(owner->bars));
            return -16;
        }
        result = nus_pci_cf8cfc_read_bar(
            pci, bus, device, function, header_type, i, &decoded);
        if (result != 0 || decoded.assigned != 1u || decoded.is_io != 0u) {
            zero_bytes(owner->bars, sizeof(owner->bars));
            return -17;
        }
        result = nus_pci_validate_mmio_bar_range(
            &decoded, size, physical_address_bits, &ranges[i]);
        if (result != 0) {
            zero_bytes(owner->bars, sizeof(owner->bars));
            return -18;
        }
        owner->bars[i].physical_base = decoded.physical_base;
        owner->bars[i].size = size;
        owner->bars[i].assigned = decoded.assigned;
        owner->bars[i].is_io = decoded.is_io;
        owner->bars[i].is_64bit = decoded.is_64bit;
    }

    /* BAR resources must not alias each other, even if the capabilities do. */
    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i) {
        uint8_t j;
        if ((required_mask & (uint8_t)(1u << i)) == 0u) continue;
        for (j = (uint8_t)(i + 1u); j < NUS_PCI_BAR_COUNT; ++j) {
            if ((required_mask & (uint8_t)(1u << j)) == 0u) continue;
            if (ranges[i].base <= ranges[j].last_byte &&
                ranges[j].base <= ranges[i].last_byte) {
                zero_bytes(owner->bars, sizeof(owner->bars));
                return -19;
            }
        }
    }

    /* Every referenced BAR needs a separate, caller-owned backend context. */
    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i) {
        uint8_t j;
        if ((required_mask & (uint8_t)(1u << i)) == 0u) continue;
        if (mapping_ops[i].context == NULL ||
            overlaps(owner, sizeof(*owner), mapping_ops[i].context, 1u) ||
            overlaps(pci, sizeof(*pci), mapping_ops[i].context, 1u) ||
            overlaps(capabilities, sizeof(*capabilities),
                     mapping_ops[i].context, 1u) ||
            overlaps(trusted_bar_sizes,
                     sizeof(uint64_t) * NUS_PCI_BAR_COUNT,
                     mapping_ops[i].context, 1u) ||
            overlaps(mapping_ops,
                     sizeof(nus_pci_mmio_mapping_ops) * NUS_PCI_BAR_COUNT,
                     mapping_ops[i].context, 1u)) {
            zero_bytes(owner->bars, sizeof(owner->bars));
            return -20;
        }
        for (j = (uint8_t)(i + 1u); j < NUS_PCI_BAR_COUNT; ++j) {
            if ((required_mask & (uint8_t)(1u << j)) != 0u &&
                mapping_ops[i].context == mapping_ops[j].context) {
                zero_bytes(owner->bars, sizeof(owner->bars));
                return -20;
            }
        }
    }

    /* Second pass: create one independent mapping transaction per used BAR. */
    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i) {
        uint8_t bit = (uint8_t)(1u << i);
        if ((required_mask & bit) == 0u) continue;

        owner->mapped_mask = (uint8_t)(owner->mapped_mask | bit);
        result = nus_pci_mmio_mapping_create(
            &mapping_ops[i], &ranges[i], &owner->mappings[i]);
        if (result != 0) {
            if (destroy_mappings(owner) != 0) return -20;
            return -21;
        }
    }

    owner->initialized = 1u;
    return 0;
}

volatile uint8_t *nus_virtio_blk_pci_mmio_owner_map(
    void *context, uint64_t physical_address, uint32_t length) {
    nus_virtio_blk_pci_mmio_owner *owner =
        (nus_virtio_blk_pci_mmio_owner *)context;
    uint8_t i;

    if (owner == NULL || owner->initialized != 1u || owner->faulted != 0u ||
        length == 0u || physical_address == 0u ||
        (uint64_t)(length - 1u) > UINT64_MAX - physical_address)
        return NULL;

    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i) {
        uint64_t offset;
        uint64_t virtual_address;
        uint64_t last = physical_address + (uint64_t)length - 1u;
        const nus_pci_bar_resource *bar = &owner->bars[i];

        if ((owner->mapped_mask & (uint8_t)(1u << i)) == 0u ||
            bar->assigned != 1u || physical_address < bar->physical_base)
            continue;
        offset = physical_address - bar->physical_base;
        if (offset >= bar->size || (uint64_t)length > bar->size - offset ||
            last < physical_address ||
            owner->mappings[i].state != NUS_PCI_MMIO_MAPPING_ACTIVE)
            continue;
        if (owner->mappings[i].virtual_base > UINT64_MAX - offset)
            return NULL;
        virtual_address = owner->mappings[i].virtual_base + offset;
        if (virtual_address > (uint64_t)UINTPTR_MAX ||
            (uint64_t)(length - 1u) > (uint64_t)UINTPTR_MAX - virtual_address)
            return NULL;
        return (volatile uint8_t *)(uintptr_t)virtual_address;
    }
    return NULL;
}

const nus_pci_bar_resource *nus_virtio_blk_pci_mmio_owner_bars(
    const nus_virtio_blk_pci_mmio_owner *owner) {
    if (owner == NULL || owner->initialized != 1u || owner->faulted != 0u)
        return NULL;
    return owner->bars;
}

int nus_virtio_blk_pci_mmio_owner_destroy(
    nus_virtio_blk_pci_mmio_owner *owner) {
    if (owner == NULL) return -1;
    if (owner->mapped_mask == 0u) {
        owner->initialized = 0u;
        owner->faulted = 0u;
        zero_bytes(owner->bars, sizeof(owner->bars));
        return 0;
    }
    return destroy_mappings(owner);
}
