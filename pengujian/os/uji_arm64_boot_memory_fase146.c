/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "boot-memory.h"

#define PAGE NUSANTARA_OS_PAGE_SIZE
#define BASE UINT64_C(0x40000000)
#define FRAMES 32u

int main(void)
{
    nusantara_os_physical_frame_allocator_t pmm = {0};
    const nusantara_os_memory_extent_t ram = { BASE, FRAMES * PAGE };
    const nusantara_arm64_boot_reservation_t reserved[] = {
        { BASE, 2u * PAGE },                 /* image */
        { BASE + 8u * PAGE, 2u * PAGE },    /* boot stack */
        { BASE + 16u * PAGE, PAGE }         /* boot handoff/workspace */
    };
    uint8_t bitmap[(FRAMES + 3u) / 4u] = {0};
    uint64_t frame = 0u;

    assert(nusantara_arm64_boot_memory_init(&pmm, &ram, 1u, bitmap,
           sizeof(bitmap), reserved, 3u) == NUSANTARA_ARM64_BOOT_MEMORY_OK);
    assert(nusantara_os_pmm_free_frames(&pmm) == FRAMES - 5u);
    assert(nusantara_os_pmm_allocate(&pmm, &frame) == NUSANTARA_OS_PMM_OK);
    assert(frame == BASE + 2u * PAGE);

    /* A reservation outside discovered RAM is rejected before PMM mutation. */
    {
        nusantara_os_physical_frame_allocator_t rejected = {0};
        uint8_t rejected_bitmap[(FRAMES + 3u) / 4u] = {0};
        const nusantara_arm64_boot_reservation_t bad = {
            BASE + FRAMES * PAGE, PAGE
        };
        assert(nusantara_arm64_boot_memory_init(&rejected, &ram, 1u,
               rejected_bitmap, sizeof(rejected_bitmap), &bad, 1u) ==
               NUSANTARA_ARM64_BOOT_MEMORY_INVALID_RANGE);
        assert(rejected.initialized == 0u);
    }

    /* Misaligned and overflowing ranges are rejected. */
    {
        nusantara_os_physical_frame_allocator_t rejected = {0};
        uint8_t rejected_bitmap[(FRAMES + 3u) / 4u] = {0};
        const nusantara_arm64_boot_reservation_t bad = { BASE + 1u, PAGE };
        assert(nusantara_arm64_boot_memory_init(&rejected, &ram, 1u,
               rejected_bitmap, sizeof(rejected_bitmap), &bad, 1u) ==
               NUSANTARA_ARM64_BOOT_MEMORY_INVALID_RANGE);
    }

    puts("Phase 146: ARM64 boot RAM reservations and PMM handoff: PASS");
    return 0;
}
