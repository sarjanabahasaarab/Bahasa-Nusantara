#include "../../src/runtime/os/memory/physical-frame-allocator.h"
#include "../../src/runtime/os/arch/x86_64/pmm-dma-buffer.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const nusantara_os_memory_extent_t extents[] = {
        { UINT64_C(0x100000), UINT64_C(0x10000) }
    };
    uint8_t bitmap[4];
    nusantara_os_physical_frame_allocator_t pmm;
    nus_x86_64_bootstrap_direct_map map = {0};
    nus_x86_64_pmm_dma_allocator adapter = {0};
    nus_dma_constraints constraints = {8192u, 4096u, 0u, UINT64_C(0xFFFFFFFF)};
    nus_dma_buffer buffer = {0};
    uint64_t free_before;
    uint64_t address;

    memset(bitmap, 0xFF, sizeof(bitmap));
    assert(nusantara_os_pmm_init(&pmm, extents, 1u, bitmap, sizeof(bitmap)) ==
           NUSANTARA_OS_PMM_OK);
    assert(nus_x86_64_bootstrap_direct_map_init(&map) == 0);
    assert(nus_x86_64_pmm_dma_allocator_init(&adapter, &pmm, &map) == 0);
    free_before = nusantara_os_pmm_free_frames(&pmm);

    assert(nus_dma_buffer_acquire(&constraints, nus_x86_64_pmm_dma_allocate,
                                  nus_x86_64_pmm_dma_release, &adapter,
                                  &buffer) == 0);
    assert(nusantara_os_pmm_free_frames(&pmm) == free_before - 2u);

    /* Corrupt one frame's state to simulate a stale/partially freed run. */
    assert(nusantara_os_pmm_free(&pmm,
        buffer.physical_address + NUSANTARA_OS_PAGE_SIZE) == NUSANTARA_OS_PMM_OK);
    free_before = nusantara_os_pmm_free_frames(&pmm);
    assert(nusantara_os_pmm_free_contiguous(&pmm, buffer.physical_address, 2u) ==
           NUSANTARA_OS_PMM_ALREADY_ALLOCATED);
    /* The first frame remains allocated: failed batch free changed nothing. */
    assert(nusantara_os_pmm_free(&pmm, buffer.physical_address) ==
           NUSANTARA_OS_PMM_OK);
    assert(nusantara_os_pmm_free_frames(&pmm) == free_before + 1u);

    /* Reinitialize to exercise the production DMA adapter failure path. */
    memset(bitmap, 0xFF, sizeof(bitmap));
    memset(&pmm, 0, sizeof(pmm));
    memset(&map, 0, sizeof(map));
    memset(&adapter, 0, sizeof(adapter));
    memset(&buffer, 0, sizeof(buffer));
    assert(nusantara_os_pmm_init(&pmm, extents, 1u, bitmap, sizeof(bitmap)) ==
           NUSANTARA_OS_PMM_OK);
    assert(nus_x86_64_bootstrap_direct_map_init(&map) == 0);
    assert(nus_x86_64_pmm_dma_allocator_init(&adapter, &pmm, &map) == 0);
    assert(nus_dma_buffer_acquire(&constraints, nus_x86_64_pmm_dma_allocate,
                                  nus_x86_64_pmm_dma_release, &adapter,
                                  &buffer) == 0);
    address = buffer.physical_address;
    assert(nusantara_os_pmm_free(&pmm, address + NUSANTARA_OS_PAGE_SIZE) ==
           NUSANTARA_OS_PMM_OK);
    free_before = nusantara_os_pmm_free_frames(&pmm);
    assert(nus_dma_buffer_release(nus_x86_64_pmm_dma_release, &adapter,
                                  &buffer) == -3);
    assert(adapter.faulted == 1u);
    assert(buffer.physical_address == address);
    assert(buffer.length == constraints.length);
    assert(nusantara_os_pmm_free_frames(&pmm) == free_before);
    /* The still-allocated first page was not freed by the failed release. */
    assert(nusantara_os_pmm_free(&pmm, address) == NUSANTARA_OS_PMM_OK);

    puts("[LULUS] Phase 661 atomic contiguous PMM release");
    return 0;
}
