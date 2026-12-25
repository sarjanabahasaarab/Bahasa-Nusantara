#include <assert.h>
#include <stdint.h>
#include "../../src/runtime/os/components/03-physical-frame-allocator.h"

#define FRAME_SIZE 4096u
#define FRAME_COUNT 16u

int main(void) {
    nus_pmm_allocator pmm;
    uint8_t allocated[2] = {0xFFu, 0xFFu};
    uint8_t reserved[2] = {0xFFu, 0xFFu};
    uint64_t address = UINT64_C(0xDEADBEEF);

    assert(nus_pmm_init(&pmm, 0x100000u, FRAME_COUNT * FRAME_SIZE,
                        FRAME_SIZE, allocated, reserved, sizeof allocated) == NUS_PMM_OK);
    assert(pmm.frame_count == FRAME_COUNT && pmm.free_frames == FRAME_COUNT);
    assert(allocated[0] == 0u && allocated[1] == 0u);
    assert(reserved[0] == 0u && reserved[1] == 0u);

    assert(nus_pmm_reserve(&pmm, 0x100000u, FRAME_SIZE) == NUS_PMM_OK);
    assert(nus_pmm_reserve(&pmm, 0x104000u, 2u * FRAME_SIZE) == NUS_PMM_OK);
    assert(nus_pmm_reserve(&pmm, 0x104000u, 2u * FRAME_SIZE) == NUS_PMM_OK);
    assert(pmm.free_frames == FRAME_COUNT - 3u);
    assert(nus_pmm_reserve(&pmm, 0x104001u, FRAME_SIZE) == NUS_PMM_INVALID);
    assert(nus_pmm_reserve(&pmm, 0x10F000u, 2u * FRAME_SIZE) == NUS_PMM_RANGE);

    /* Physical alignment is computed from the actual base PFN. */
    assert(nus_pmm_alloc(&pmm, 2u, 4u, &address) == NUS_PMM_OK);
    assert(address == 0x108000u);
    assert(((address / FRAME_SIZE) % 4u) == 0u);
    assert(pmm.free_frames == FRAME_COUNT - 5u);

    assert(nus_pmm_reserve(&pmm, address, FRAME_SIZE) == NUS_PMM_CONFLICT);
    assert(nus_pmm_free(&pmm, address, 2u) == NUS_PMM_OK);
    assert(pmm.free_frames == FRAME_COUNT - 3u);
    assert(nus_pmm_free(&pmm, address, 2u) == NUS_PMM_CONFLICT);
    assert(nus_pmm_free(&pmm, 0x100000u, 1u) == NUS_PMM_CONFLICT);

    /* Failed multi-frame free must not partially release earlier frames. */
    assert(nus_pmm_alloc(&pmm, 1u, 1u, &address) == NUS_PMM_OK);
    {
        uint64_t second;
        assert(nus_pmm_alloc(&pmm, 1u, 1u, &second) == NUS_PMM_OK);
        assert(nus_pmm_free(&pmm, second, 1u) == NUS_PMM_OK);
        assert(nus_pmm_free(&pmm, address, 2u) == NUS_PMM_CONFLICT);
        assert(nus_pmm_free(&pmm, address, 1u) == NUS_PMM_OK);
    }

    assert(nus_pmm_alloc(&pmm, 0u, 1u, &address) == NUS_PMM_INVALID);
    assert(nus_pmm_alloc(&pmm, 1u, 0u, &address) == NUS_PMM_INVALID);
    assert(nus_pmm_alloc(&pmm, FRAME_COUNT, 1u, &address) == NUS_PMM_NO_MEMORY);
    assert(nus_pmm_free(&pmm, 0x100001u, 1u) == NUS_PMM_INVALID);
    assert(nus_pmm_free(&pmm, 0x200000u, 1u) == NUS_PMM_RANGE);

    assert(nus_pmm_init(&pmm, 0x100000u, FRAME_COUNT * FRAME_SIZE,
                        FRAME_SIZE, allocated, reserved, 1u) == NUS_PMM_INVALID);
    assert(nus_pmm_init(&pmm, 0x100001u, FRAME_COUNT * FRAME_SIZE,
                        FRAME_SIZE, allocated, reserved, sizeof allocated) == NUS_PMM_INVALID);
    assert(nus_pmm_init(&pmm, 0x100000u, FRAME_COUNT * FRAME_SIZE,
                        FRAME_SIZE, allocated, allocated, sizeof allocated) == NUS_PMM_INVALID);

    /* A base PFN that is not aligned to two frames still gets physical alignment. */
    {
        uint8_t used[1], held[1];
        assert(nus_pmm_init(&pmm, 0x101000u, 4u * FRAME_SIZE,
                            FRAME_SIZE, used, held, sizeof used) == NUS_PMM_OK);
        assert(nus_pmm_alloc(&pmm, 1u, 2u, &address) == NUS_PMM_OK);
        assert(address == 0x102000u);
        assert((address / FRAME_SIZE) % 2u == 0u);
    }
    return 0;
}
