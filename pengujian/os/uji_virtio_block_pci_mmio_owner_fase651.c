/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block-pci-mmio-owner.h"
#include "../../src/runtime/os/arch/x86_64/x86-64-virtual-layout.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define PCI_ADDRESS_PORT 0x0CF8u
#define PCI_DATA_PORT 0x0CFCu
#define PAGE_SIZE UINT64_C(4096)

typedef struct fake_pci {
    uint32_t address;
    uint32_t words[64];
    uint32_t lock_count;
    uint32_t unlock_count;
} fake_pci;

typedef struct fake_mapping {
    uint64_t virtual_base;
    uint64_t physical_base;
    uint64_t size;
    uint32_t reserve_calls;
    uint32_t map_calls;
    uint32_t unmap_calls;
    uint32_t release_calls;
    uint8_t fail_map;
    uint8_t fail_unmap;
    uint8_t fail_release;
} fake_mapping;

static uint32_t pci_in32(void *context, uint16_t port) {
    fake_pci *pci = (fake_pci *)context;
    if (port != PCI_DATA_PORT) return 0u;
    return pci->words[(pci->address & 0xFCu) >> 2];
}

static void pci_out32(void *context, uint16_t port, uint32_t value) {
    fake_pci *pci = (fake_pci *)context;
    if (port == PCI_ADDRESS_PORT) pci->address = value;
}

static void pci_lock(void *context) {
    ++((fake_pci *)context)->lock_count;
}

static void pci_unlock(void *context) {
    ++((fake_pci *)context)->unlock_count;
}

static int map_reserve(void *context, uint64_t size, uint64_t alignment,
                       uint64_t *virtual_base) {
    fake_mapping *mapping = (fake_mapping *)context;
    assert(size != 0u);
    assert(alignment == PAGE_SIZE);
    ++mapping->reserve_calls;
    mapping->size = size;
    *virtual_base = mapping->virtual_base;
    return 0;
}

static int map_pages(void *context, uint64_t virtual_base,
                     uint64_t physical_base, uint64_t size,
                     uint8_t cache_policy) {
    fake_mapping *mapping = (fake_mapping *)context;
    ++mapping->map_calls;
    assert(virtual_base == mapping->virtual_base);
    assert(size == mapping->size);
    assert(cache_policy == NUS_PCI_MMIO_CACHE_DEVICE);
    mapping->physical_base = physical_base;
    return mapping->fail_map != 0u ? -1 : 0;
}

static int unmap_pages(void *context, uint64_t virtual_base, uint64_t size) {
    fake_mapping *mapping = (fake_mapping *)context;
    ++mapping->unmap_calls;
    assert(virtual_base == mapping->virtual_base);
    assert(size == mapping->size);
    return mapping->fail_unmap != 0u ? -1 : 0;
}

static int map_release(void *context, uint64_t virtual_base, uint64_t size) {
    fake_mapping *mapping = (fake_mapping *)context;
    ++mapping->release_calls;
    assert(virtual_base == mapping->virtual_base);
    assert(size == mapping->size);
    return mapping->fail_release != 0u ? -1 : 0;
}

static void initialize_pci(nus_pci_cf8cfc *pci, fake_pci *fake) {
    const nus_pci_io io = {
        fake, pci_in32, pci_out32, pci_lock, pci_unlock
    };

    /* BAR0: 32-bit MMIO at 0xFEB00000, size supplied by trusted platform. */
    fake->words[0x10u / 4u] = UINT32_C(0xFEB00000);
    /* BAR2/BAR3: 64-bit MMIO at 0x00000001FEC00000. */
    fake->words[0x18u / 4u] = UINT32_C(0xFEC00004);
    fake->words[0x1Cu / 4u] = UINT32_C(0x00000001);

    assert(nus_pci_cf8cfc_init(pci, &io, 0u, 0u) == 0);
}

static void initialize_capabilities(nus_virtio_pci_capability_set *caps) {
    *caps = (nus_virtio_pci_capability_set){0};
    caps->vendor_id = NUS_VIRTIO_PCI_VENDOR_ID;
    caps->device_id = 0x1042u;
    caps->count = 3u;

    caps->entries[0].cfg_type = NUS_VIRTIO_PCI_CAP_COMMON;
    caps->entries[0].bar = 0u;
    caps->entries[0].offset = 0x1000u;
    caps->entries[0].length = 56u;

    caps->entries[1].cfg_type = NUS_VIRTIO_PCI_CAP_DEVICE;
    caps->entries[1].bar = 0u;
    caps->entries[1].offset = 0x2000u;
    caps->entries[1].length = 8u;

    caps->entries[2].cfg_type = NUS_VIRTIO_PCI_CAP_NOTIFY;
    caps->entries[2].bar = 2u;
    caps->entries[2].offset = 0x3000u;
    caps->entries[2].length = 0x1000u;
    caps->entries[2].notify_multiplier = 4u;
    caps->entries[2].has_notify_multiplier = 1u;
}

static void initialize_mappings(
    fake_mapping fake[NUS_PCI_BAR_COUNT],
    nus_pci_mmio_mapping_ops ops[NUS_PCI_BAR_COUNT]) {
    uint8_t i;
    for (i = 0u; i < NUS_PCI_BAR_COUNT; ++i) {
        fake[i] = (fake_mapping){0};
        fake[i].virtual_base =
            NUS_X86_64_VA_PCI_MMIO_BASE + (uint64_t)i * UINT64_C(0x100000);
        ops[i].context = &fake[i];
        ops[i].reserve = map_reserve;
        ops[i].map = map_pages;
        ops[i].unmap = unmap_pages;
        ops[i].release = map_release;
    }
}

static void test_maps_each_referenced_bar_once_and_resolves_capabilities(void) {
    fake_pci fake_config = {0};
    fake_mapping fake_maps[NUS_PCI_BAR_COUNT];
    nus_pci_mmio_mapping_ops ops[NUS_PCI_BAR_COUNT] = {{0}};
    nus_pci_cf8cfc pci = {0};
    nus_virtio_pci_capability_set caps;
    nus_virtio_blk_pci_mmio_owner owner = {0};
    const uint64_t sizes[NUS_PCI_BAR_COUNT] = {
        UINT64_C(0x10000), 0u, UINT64_C(0x20000), 0u, 0u, 0u
    };
    const nus_pci_bar_resource *bars;
    volatile uint8_t *common;
    volatile uint8_t *device;
    volatile uint8_t *notify;

    initialize_pci(&pci, &fake_config);
    initialize_capabilities(&caps);
    initialize_mappings(fake_maps, ops);

    assert(nus_virtio_blk_pci_mmio_owner_init(
        &owner, &pci, 0u, 0u, 0u, 0u, &caps, sizes, 52u, ops) == 0);
    assert(owner.initialized == 1u);
    assert(owner.faulted == 0u);
    assert(owner.mapped_mask == 0x05u);
    assert(fake_maps[0].reserve_calls == 1u);
    assert(fake_maps[0].map_calls == 1u);
    assert(fake_maps[2].reserve_calls == 1u);
    assert(fake_maps[2].map_calls == 1u);
    assert(fake_maps[1].map_calls == 0u);

    bars = nus_virtio_blk_pci_mmio_owner_bars(&owner);
    assert(bars != NULL);
    assert(bars[0].physical_base == UINT64_C(0xFEB00000));
    assert(bars[0].size == UINT64_C(0x10000));
    assert(bars[0].assigned == 1u);
    assert(bars[2].physical_base == UINT64_C(0x1FEC00000));
    assert(bars[2].is_64bit == 1u);

    common = nus_virtio_blk_pci_mmio_owner_map(
        &owner, UINT64_C(0xFEB01000), 56u);
    device = nus_virtio_blk_pci_mmio_owner_map(
        &owner, UINT64_C(0xFEB02000), 8u);
    notify = nus_virtio_blk_pci_mmio_owner_map(
        &owner, UINT64_C(0x1FEC03000), 0x1000u);
    assert((uintptr_t)common ==
        (uintptr_t)(fake_maps[0].virtual_base + UINT64_C(0x1000)));
    assert((uintptr_t)device ==
        (uintptr_t)(fake_maps[0].virtual_base + UINT64_C(0x2000)));
    assert((uintptr_t)notify ==
        (uintptr_t)(fake_maps[2].virtual_base + UINT64_C(0x3000)));
    assert(nus_virtio_blk_pci_mmio_owner_map(
        &owner, UINT64_C(0xFEB0FFF0), 32u) == NULL);
    assert(nus_virtio_blk_pci_mmio_owner_map(
        &owner, UINT64_C(0xDEAD0000), 16u) == NULL);

    assert(fake_config.lock_count == fake_config.unlock_count);
    assert(nus_virtio_blk_pci_mmio_owner_destroy(&owner) == 0);
    assert(owner.initialized == 0u && owner.mapped_mask == 0u);
    assert(fake_maps[0].unmap_calls == 1u);
    assert(fake_maps[0].release_calls == 1u);
    assert(fake_maps[2].unmap_calls == 1u);
    assert(fake_maps[2].release_calls == 1u);
}

static void test_invalid_capability_range_is_rejected_before_mapping(void) {
    fake_pci fake_config = {0};
    fake_mapping fake_maps[NUS_PCI_BAR_COUNT];
    nus_pci_mmio_mapping_ops ops[NUS_PCI_BAR_COUNT] = {{0}};
    nus_pci_cf8cfc pci = {0};
    nus_virtio_pci_capability_set caps;
    nus_virtio_blk_pci_mmio_owner owner = {0};
    const uint64_t sizes[NUS_PCI_BAR_COUNT] = {
        UINT64_C(0x10000), 0u, UINT64_C(0x20000), 0u, 0u, 0u
    };

    initialize_pci(&pci, &fake_config);
    initialize_capabilities(&caps);
    initialize_mappings(fake_maps, ops);
    caps.entries[1].offset = 0x10000u;

    assert(nus_virtio_blk_pci_mmio_owner_init(
        &owner, &pci, 0u, 0u, 0u, 0u, &caps, sizes, 52u, ops) == -15);
    assert(owner.mapped_mask == 0u);
    assert(fake_maps[0].map_calls == 0u);
    assert(fake_maps[2].map_calls == 0u);
}

static void test_upper_half_of_64_bit_bar_is_not_mappable(void) {
    fake_pci fake_config = {0};
    fake_mapping fake_maps[NUS_PCI_BAR_COUNT];
    nus_pci_mmio_mapping_ops ops[NUS_PCI_BAR_COUNT] = {{0}};
    nus_pci_cf8cfc pci = {0};
    nus_virtio_pci_capability_set caps;
    nus_virtio_blk_pci_mmio_owner owner = {0};
    const uint64_t sizes[NUS_PCI_BAR_COUNT] = {
        UINT64_C(0x10000), 0u, UINT64_C(0x20000), UINT64_C(0x20000), 0u, 0u
    };

    initialize_pci(&pci, &fake_config);
    initialize_capabilities(&caps);
    initialize_mappings(fake_maps, ops);
    caps.entries[2].bar = 3u;

    assert(nus_virtio_blk_pci_mmio_owner_init(
        &owner, &pci, 0u, 0u, 0u, 0u, &caps, sizes, 52u, ops) == -17);
    assert(owner.mapped_mask == 0u);
    assert(fake_maps[0].map_calls == 0u);
    assert(fake_maps[3].map_calls == 0u);
}

static void test_failed_rollback_retains_mapping_for_retry(void) {
    fake_pci fake_config = {0};
    fake_mapping fake_maps[NUS_PCI_BAR_COUNT];
    nus_pci_mmio_mapping_ops ops[NUS_PCI_BAR_COUNT] = {{0}};
    nus_pci_cf8cfc pci = {0};
    nus_virtio_pci_capability_set caps;
    nus_virtio_blk_pci_mmio_owner owner = {0};
    const uint64_t sizes[NUS_PCI_BAR_COUNT] = {
        UINT64_C(0x10000), 0u, UINT64_C(0x20000), 0u, 0u, 0u
    };

    initialize_pci(&pci, &fake_config);
    initialize_capabilities(&caps);
    initialize_mappings(fake_maps, ops);
    fake_maps[2].fail_map = 1u;
    fake_maps[2].fail_unmap = 1u;

    assert(nus_virtio_blk_pci_mmio_owner_init(
        &owner, &pci, 0u, 0u, 0u, 0u, &caps, sizes, 52u, ops) == -22);
    assert(owner.initialized == 0u);
    assert(owner.faulted == 1u);
    assert(owner.mapped_mask == 0x04u);
    assert(fake_maps[0].unmap_calls == 1u);
    assert(fake_maps[0].release_calls == 1u);
    assert(fake_maps[2].unmap_calls >= 2u);
    assert(fake_maps[2].release_calls == 0u);

    fake_maps[2].fail_unmap = 0u;
    assert(nus_virtio_blk_pci_mmio_owner_destroy(&owner) == 0);
    assert(owner.mapped_mask == 0u);
    assert(owner.faulted == 0u);
    assert(fake_maps[2].release_calls == 1u);
}

int main(void) {
    test_maps_each_referenced_bar_once_and_resolves_capabilities();
    test_invalid_capability_range_is_rejected_before_mapping();
    test_upper_half_of_64_bit_bar_is_not_mappable();
    test_failed_rollback_retains_mapping_for_retry();

    puts("[LULUS] Phase 651 PCI BAR mapping owner: trusted ranges, 64-bit BARs, "
         "stable capability aliases and retryable rollback.");
    return 0;
}
