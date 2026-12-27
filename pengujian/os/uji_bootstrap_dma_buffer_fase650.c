/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/bootstrap-dma-buffer.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define PAGE_SIZE UINT64_C(4096)
#define TEST_FRAME_CAPACITY 16u

typedef struct fake_pmm {
    uint64_t next;
    uint64_t released[TEST_FRAME_CAPACITY];
    uint32_t allocation_calls;
    uint32_t release_calls;
    uint32_t fail_allocate_after;
    uint64_t fail_release_address;
    uint8_t noncontiguous;
} fake_pmm;

static fake_pmm *active_pmm;

static uint64_t allocate_frame(void) {
    fake_pmm *pmm = active_pmm;
    uint64_t result;

    ++pmm->allocation_calls;
    if (pmm->fail_allocate_after != 0u &&
        pmm->allocation_calls > pmm->fail_allocate_after)
        return 0u;

    result = pmm->next;
    pmm->next += pmm->noncontiguous != 0u ? 2u * PAGE_SIZE : PAGE_SIZE;
    return result;
}

static uint64_t release_frame(uint64_t physical_address) {
    fake_pmm *pmm = active_pmm;

    assert(pmm->release_calls < TEST_FRAME_CAPACITY);
    pmm->released[pmm->release_calls++] = physical_address;
    return physical_address == pmm->fail_release_address ? 0u : 1u;
}


static uint64_t release_run(uint64_t base, uint64_t count) {
    fake_pmm *pmm = active_pmm;
    uint64_t i;
    if (count == 0u || count > TEST_FRAME_CAPACITY ||
        base > UINT64_MAX - count * PAGE_SIZE) return 0u;
    for (i = 0u; i < count; ++i)
        if (base + i * PAGE_SIZE == pmm->fail_release_address) return 0u;
    for (i = 0u; i < count; ++i) {
        assert(pmm->release_calls < TEST_FRAME_CAPACITY);
        pmm->released[pmm->release_calls++] = base + i * PAGE_SIZE;
    }
    return 1u;
}

static void initialize_allocator(
    fake_pmm *pmm,
    nus_x86_64_bootstrap_direct_map *map,
    nus_x86_64_bootstrap_dma_allocator *allocator) {
    active_pmm = pmm;
    assert(nus_x86_64_bootstrap_direct_map_init(map) == 0);
    assert(nus_x86_64_bootstrap_dma_allocator_init(
        allocator, allocate_frame, release_frame, release_run, map) == 0);
}

static void test_contiguous_allocation_and_release(void) {
    fake_pmm pmm = {0};
    nus_x86_64_bootstrap_direct_map map = {0};
    nus_x86_64_bootstrap_dma_allocator allocator = {0};
    nus_dma_constraints constraints = {
        8192u, 4096u, 0u, UINT64_C(0xFFFFFFFF)
    };
    nus_dma_buffer buffer = {0};

    pmm.next = UINT64_C(0x300000);
    initialize_allocator(&pmm, &map, &allocator);

    assert(nus_dma_buffer_acquire(&constraints,
        nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,
        &allocator, &buffer) == 0);
    assert(buffer.physical_address == UINT64_C(0x300000));
    assert(buffer.virtual_address ==
        (uintptr_t)(map.virtual_base + UINT64_C(0x300000)));
    assert(buffer.length == constraints.length);
    assert(buffer.allocator_token == &allocator);
    assert(pmm.allocation_calls == 2u);
    assert(pmm.release_calls == 0u);

    nus_dma_buffer_release(nus_x86_64_bootstrap_dma_release,
                           &allocator, &buffer);
    assert(buffer.physical_address == 0u);
    assert(buffer.virtual_address == (uintptr_t)0u);
    assert(buffer.length == 0u);
    assert(buffer.allocator_token == NULL);
    assert(pmm.release_calls == 2u);
    assert(pmm.released[0] == UINT64_C(0x300000));
    assert(pmm.released[1] == UINT64_C(0x301000));
    assert(allocator.faulted == 0u);
}

static void test_noncontiguous_run_is_fully_released(void) {
    fake_pmm pmm = {0};
    nus_x86_64_bootstrap_direct_map map = {0};
    nus_x86_64_bootstrap_dma_allocator allocator = {0};
    nus_dma_constraints constraints = {
        8192u, 4096u, 0u, UINT64_C(0xFFFFFFFF)
    };
    nus_dma_buffer buffer = {0};

    pmm.next = UINT64_C(0x400000);
    pmm.noncontiguous = 1u;
    initialize_allocator(&pmm, &map, &allocator);

    assert(nus_dma_buffer_acquire(&constraints,
        nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,
        &allocator, &buffer) == -4);
    assert(pmm.allocation_calls == 2u);
    assert(pmm.release_calls == 2u);
    assert(pmm.released[0] == UINT64_C(0x402000));
    assert(pmm.released[1] == UINT64_C(0x400000));
    assert(allocator.faulted == 0u);
    assert(buffer.physical_address == 0u);
    assert(buffer.virtual_address == (uintptr_t)0u);
}

static void test_physical_ceiling_rejection(void) {
    fake_pmm pmm = {0};
    nus_x86_64_bootstrap_direct_map map = {0};
    nus_x86_64_bootstrap_dma_allocator allocator = {0};
    nus_dma_constraints constraints = {
        4096u, 4096u, 0u, UINT64_C(0x2FFFFF)
    };
    nus_dma_buffer buffer = {0};

    pmm.next = UINT64_C(0x300000);
    initialize_allocator(&pmm, &map, &allocator);

    assert(nus_dma_buffer_acquire(&constraints,
        nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,
        &allocator, &buffer) == -4);
    assert(pmm.allocation_calls == 1u);
    assert(pmm.release_calls == 1u);
    assert(pmm.released[0] == UINT64_C(0x300000));
    assert(allocator.faulted == 0u);
}

static void test_cleanup_is_atomic_after_release_failure(void) {
    fake_pmm pmm = {0};
    nus_x86_64_bootstrap_direct_map map = {0};
    nus_x86_64_bootstrap_dma_allocator allocator = {0};
    nus_dma_constraints constraints = {
        12288u, 4096u, 0u, UINT64_C(0xFFFFFFFF)
    };
    nus_dma_buffer buffer = {0};

    pmm.next = UINT64_C(0x500000);
    pmm.fail_allocate_after = 2u;
    pmm.fail_release_address = UINT64_C(0x500000);
    initialize_allocator(&pmm, &map, &allocator);

    assert(nus_dma_buffer_acquire(&constraints,
        nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,
        &allocator, &buffer) == -4);
    assert(pmm.allocation_calls == 3u);
    assert(pmm.release_calls == 0u);
    assert(allocator.faulted == 1u);
    assert(buffer.physical_address == 0u);
    assert(buffer.virtual_address == (uintptr_t)0u);
}

static void test_explicit_release_failure_faults_allocator_closed(void) {
    fake_pmm pmm = {0};
    nus_x86_64_bootstrap_direct_map map = {0};
    nus_x86_64_bootstrap_dma_allocator allocator = {0};
    nus_dma_constraints constraints = {
        8192u, 4096u, 0u, UINT64_C(0xFFFFFFFF)
    };
    nus_dma_buffer buffer = {0};
    uint64_t original_physical;
    uintptr_t original_virtual;

    pmm.next = UINT64_C(0x600000);
    initialize_allocator(&pmm, &map, &allocator);

    assert(nus_dma_buffer_acquire(&constraints,
        nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,
        &allocator, &buffer) == 0);
    original_physical = buffer.physical_address;
    original_virtual = buffer.virtual_address;
    pmm.fail_release_address = original_physical;

    nus_x86_64_bootstrap_dma_release(&allocator, &buffer);
    assert(pmm.release_calls == 0u);
    assert(allocator.faulted == 1u);
    assert(buffer.physical_address == original_physical);
    assert(buffer.virtual_address == original_virtual);
    assert(buffer.length == constraints.length);
    assert(buffer.allocator_token == &allocator);
}

int main(void) {
    test_contiguous_allocation_and_release();
    test_noncontiguous_run_is_fully_released();
    test_physical_ceiling_rejection();
    test_cleanup_is_atomic_after_release_failure();
    test_explicit_release_failure_faults_allocator_closed();

    puts("[LULUS] Phase 650 bootstrap PMM DMA allocator: allocation, "
         "contiguity, ceilings, complete cleanup and fault closure.");
    return 0;
}
