#include "../../src/runtime/os/arch/x86_64/dma-buffer.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_allocator {
    _Alignas(64) uint8_t memory[4096];
    uint64_t physical;
    uint32_t length;
    unsigned allocations;
    unsigned releases;
    int fail;
    int fail_release;
} fake_allocator;

static int fake_allocate(void *context, uint32_t length, uint32_t alignment,
                         uint64_t max_address, nus_dma_buffer *buffer) {
    fake_allocator *allocator = (fake_allocator *)context;
    (void)alignment;
    (void)max_address;
    ++allocator->allocations;
    if (allocator->fail != 0) return -1;
    buffer->physical_address = allocator->physical;
    buffer->virtual_address = (uintptr_t)allocator->memory;
    buffer->length = allocator->length == 0u ? length : allocator->length;
    buffer->allocator_token = allocator;
    return 0;
}

static void fake_release(void *context, nus_dma_buffer *buffer) {
    fake_allocator *allocator = (fake_allocator *)context;
    ++allocator->releases;
    if (allocator->fail_release != 0) return;
    buffer->physical_address = 0u;
    buffer->virtual_address = (uintptr_t)0u;
    buffer->length = 0u;
    buffer->allocator_token = NULL;
}

static void reset(fake_allocator *allocator) {
    memset(allocator, 0, sizeof(*allocator));
    allocator->physical = UINT64_C(0x200000);
}

int main(void) {
    fake_allocator allocator;
    nus_dma_constraints constraints = {
        512u, 64u, 4096u, UINT64_C(0xFFFFFFFF)
    };
    nus_dma_buffer buffer = {0};

    reset(&allocator);
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == 0);
    assert(buffer.length == 512u);
    assert(buffer.physical_address == UINT64_C(0x200000));
    assert(buffer.virtual_address == (uintptr_t)allocator.memory);
    assert(allocator.allocations == 1u && allocator.releases == 0u);

    /* Re-acquiring into a live buffer must preserve its ownership metadata. */
    {
        nus_dma_buffer original = buffer;
        assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                      &allocator, &buffer) == -7);
        assert(memcmp(&buffer, &original, sizeof(buffer)) == 0);
        assert(allocator.allocations == 1u && allocator.releases == 0u);
    }
    assert(nus_dma_buffer_release(fake_release, &allocator, &buffer) == 0);
    assert(allocator.releases == 1u && buffer.virtual_address == (uintptr_t)0u);

    /* Failed backend release must retain the exact ownership token. */
    reset(&allocator);
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == 0);
    {
        nus_dma_buffer original = buffer;
        allocator.fail_release = 1;
        assert(nus_dma_buffer_release(fake_release, &allocator, &buffer) == -3);
        assert(memcmp(&buffer, &original, sizeof(buffer)) == 0);
        allocator.fail_release = 0;
        assert(nus_dma_buffer_release(fake_release, &allocator, &buffer) == 0);
        assert(buffer.physical_address == 0u);
        assert(buffer.virtual_address == (uintptr_t)0u);
        assert(buffer.length == 0u && buffer.allocator_token == NULL);
    }

    reset(&allocator);
    allocator.physical = UINT64_C(0x2000F00);
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -5);
    assert(allocator.releases == 1u && buffer.virtual_address == (uintptr_t)0u);

    reset(&allocator);
    allocator.physical = UINT64_C(0x100000000);
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -5);
    assert(allocator.releases == 1u);

    reset(&allocator);
    allocator.physical = UINT64_MAX - UINT64_C(0xFF);
    constraints.length = 512u;
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -5);
    assert(allocator.releases == 1u);

    reset(&allocator);
    allocator.length = 256u;
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -5);
    assert(allocator.releases == 1u);

    /* Failed cleanup of an invalid allocation remains visible to the caller. */
    reset(&allocator);
    allocator.physical = UINT64_C(0x100000000);
    allocator.fail_release = 1;
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -6);
    assert(buffer.physical_address == allocator.physical);
    assert(buffer.virtual_address == (uintptr_t)allocator.memory);
    assert(buffer.allocator_token == &allocator);
    allocator.fail_release = 0;
    assert(nus_dma_buffer_release(fake_release, &allocator, &buffer) == 0);

    reset(&allocator);
    constraints.alignment = 48u;
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -2);
    assert(allocator.allocations == 0u);

    reset(&allocator);
    constraints.alignment = 64u;
    constraints.length = 8192u;
    constraints.boundary = 4096u;
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -2);
    assert(allocator.allocations == 0u);

    reset(&allocator);
    constraints.length = 512u;
    allocator.fail = 1;
    assert(nus_dma_buffer_acquire(&constraints, fake_allocate, fake_release,
                                  &allocator, &buffer) == -4);
    assert(allocator.releases == 0u);

    {
        nus_dma_buffer first = {
            UINT64_C(0x300000), (uintptr_t)0x100000u, 128u, NULL
        };
        nus_dma_buffer second = {
            UINT64_C(0x300080), (uintptr_t)0x200000u, 128u, NULL
        };
        assert(nus_dma_buffers_disjoint(&first, &second) == 1);

        second.physical_address = UINT64_C(0x30007F);
        assert(nus_dma_buffers_disjoint(&first, &second) == 0);

        second.physical_address = UINT64_C(0x400000);
        second.virtual_address = (uintptr_t)0x10007Fu;
        assert(nus_dma_buffers_disjoint(&first, &second) == 0);

        second.virtual_address = (uintptr_t)0x200000u;
        second.physical_address = UINT64_MAX - 15u;
        second.length = 32u;
        assert(nus_dma_buffers_disjoint(&first, &second) == -1);
        assert(nus_dma_buffers_disjoint(&first, NULL) == -1);
    }

    puts("[LULUS] Phase 531 DMA ownership release and retry contract");
    return 0;
}
