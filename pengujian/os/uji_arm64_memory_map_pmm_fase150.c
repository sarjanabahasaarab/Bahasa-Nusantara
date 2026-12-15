/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "boot-memory.h"
#include "memory-map.h"
#define PAGE NUSANTARA_OS_PAGE_SIZE
#define BASE UINT64_C(0x40000000)
int main(void) {
    const nusantara_os_memory_extent_t ram_in[] = {
        {BASE + 8u * PAGE, 8u * PAGE},
        {BASE, 8u * PAGE},
        {BASE + 16u * PAGE, 16u * PAGE}
    };
    const nusantara_os_memory_extent_t reserved_in[] = {
        {BASE + 8u * PAGE, 2u * PAGE},
        {BASE, 2u * PAGE},
        {BASE + 16u * PAGE, PAGE}
    };
    nusantara_os_memory_extent_t ram[4], reserved[4];
    size_t ram_count = 0u, reserved_count = 0u;
    nusantara_os_physical_frame_allocator_t pmm = {0};
    uint8_t bitmap[8] = {0};
    uint64_t frame = 0u;

    assert(nusantara_arm64_memory_map_normalize(
        ram_in, 3u, reserved_in, 3u, ram, 4u, &ram_count,
        reserved, 4u, &reserved_count) == NUSANTARA_ARM64_MEMORY_MAP_OK);
    assert(ram_count == 1u && ram[0].base == BASE && ram[0].length == 32u * PAGE);
    assert(reserved_count == 3u);

    /* Failed normalization must not leak counts from the previous success. */
    {
        const nusantara_os_memory_extent_t invalid_ram = {BASE, 0u};
        ram_count = 71u;
        reserved_count = 72u;
        assert(nusantara_arm64_memory_map_normalize(
            &invalid_ram, 1u, 0, 0u, ram, 4u, &ram_count,
            reserved, 4u, &reserved_count) ==
            NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE);
        assert(ram_count == 0u && reserved_count == 0u);
    }
    /* Restore the valid normalized map for the PMM handoff below. */
    assert(nusantara_arm64_memory_map_normalize(
        ram_in, 3u, reserved_in, 3u, ram, 4u, &ram_count,
        reserved, 4u, &reserved_count) == NUSANTARA_ARM64_MEMORY_MAP_OK);

    assert(nusantara_arm64_boot_memory_init_from_map(
        &pmm, ram, ram_count, bitmap, sizeof(bitmap),
        reserved, reserved_count) == NUSANTARA_ARM64_BOOT_MEMORY_OK);
    assert(nusantara_os_pmm_total_frames(&pmm) == 32u);
    assert(nusantara_os_pmm_free_frames(&pmm) == 27u);

    assert(nusantara_os_pmm_allocate(&pmm, &frame) == NUSANTARA_OS_PMM_OK);
    assert(frame == BASE + 2u * PAGE);
    assert(nusantara_os_pmm_free(&pmm, BASE) == NUSANTARA_OS_PMM_RESERVED_FRAME);

    /* A misaligned reservation is rejected before allocator initialization. */
    {
        nusantara_os_physical_frame_allocator_t rejected = {0};
        uint8_t rejected_bitmap[8] = {0};
        const nusantara_os_memory_extent_t bad = {BASE + 1u, PAGE};
        assert(nusantara_arm64_boot_memory_init_from_map(
            &rejected, ram, ram_count, rejected_bitmap, sizeof(rejected_bitmap),
            &bad, 1u) == NUSANTARA_ARM64_BOOT_MEMORY_INVALID_RANGE);
        assert(rejected.initialized == 0u);
    }

    /* PMM's own sorted, aligned, non-overlap checks remain authoritative. */
    {
        nusantara_os_physical_frame_allocator_t rejected = {0};
        uint8_t rejected_bitmap[8] = {0};
        const nusantara_os_memory_extent_t unaligned = {BASE + 1u, PAGE};
        assert(nusantara_arm64_boot_memory_init_from_map(
            &rejected, &unaligned, 1u, rejected_bitmap, sizeof(rejected_bitmap),
            0, 0u) == NUSANTARA_ARM64_BOOT_MEMORY_PMM_ERROR);
        assert(rejected.initialized == 0u);
    }

    puts("Phase 150: normalized ARM64 memory map to PMM handoff: PASS");
    return 0;
}
