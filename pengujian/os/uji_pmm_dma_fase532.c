/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/memory/physical-frame-allocator.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const nusantara_os_memory_extent_t extents[] = {
        { UINT64_C(0x100000), UINT64_C(0x10000) },
        { UINT64_C(0x200000), UINT64_C(0x10000) }
    };
    uint8_t bitmap[8];
    nusantara_os_physical_frame_allocator_t pmm;
    uint64_t address = UINT64_C(0xDEADBEEF);

    memset(bitmap, 0xFF, sizeof(bitmap));
    assert(nusantara_os_pmm_init(&pmm, extents, 2u, bitmap, sizeof(bitmap)) ==
           NUSANTARA_OS_PMM_OK);

    /* 8 contiguous frames fit below 4 GiB and inside a 64 KiB boundary. */
    assert(nusantara_os_pmm_allocate_dma(&pmm, 8u, 4096u, 65536u,
           UINT64_C(0xFFFFFFFF), &address) == NUSANTARA_OS_PMM_OK);
    assert(address == UINT64_C(0x100000));
    assert(nusantara_os_pmm_free_frames(&pmm) == 24u);

    /* Release the exact frames to exercise alignment and boundary selection. */
    for (uint64_t offset = 0u; offset < 8u; ++offset) {
        assert(nusantara_os_pmm_free(&pmm, address + offset * 4096u) ==
               NUSANTARA_OS_PMM_OK);
    }

    /* 16 KiB alignment skips the first 4 KiB frame and finds 0x104000. */
    assert(nusantara_os_pmm_allocate_dma(&pmm, 2u, 16384u, 65536u,
           UINT64_C(0xFFFFFFFF), &address) == NUSANTARA_OS_PMM_OK);
    assert(address == UINT64_C(0x104000));

    /* Address mask is inclusive: the range must end at or below the mask. */
    assert(nusantara_os_pmm_allocate_dma(&pmm, 2u, 4096u, 0u,
           UINT64_C(0x103FFF), &address) == NUSANTARA_OS_PMM_OUT_OF_MEMORY);

    /* An allocation may not cross a 4 KiB boundary; > boundary is invalid. */
    assert(nusantara_os_pmm_allocate_dma(&pmm, 2u, 4096u, 4096u,
           UINT64_C(0xFFFFFFFF), &address) == NUSANTARA_OS_PMM_INVALID_ARGUMENT);

    /* Invalid alignment/boundary and arithmetic overflow are rejected. */
    assert(nusantara_os_pmm_allocate_dma(&pmm, 1u, 3000u, 0u,
           UINT64_MAX, &address) == NUSANTARA_OS_PMM_INVALID_ARGUMENT);
    assert(nusantara_os_pmm_allocate_dma(&pmm, 1u, 4096u, 3000u,
           UINT64_MAX, &address) == NUSANTARA_OS_PMM_INVALID_ARGUMENT);
    assert(nusantara_os_pmm_allocate_dma(&pmm, UINT64_MAX, 4096u, 0u,
           UINT64_MAX, &address) == NUSANTARA_OS_PMM_INVALID_ARGUMENT);

    /* A physical hole between extents must never be bridged. */
    assert(nusantara_os_pmm_allocate_dma(&pmm, 17u, 4096u, 0u,
           UINT64_MAX, &address) == NUSANTARA_OS_PMM_OUT_OF_MEMORY);

    puts("[LULUS] Phase 532 PMM DMA constrained contiguous allocation");
    return 0;
}
