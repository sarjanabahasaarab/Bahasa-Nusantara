#include "dma-buffer.h"

#include <stddef.h>
#include <stdint.h>

static int nus_is_power_of_two_u32(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int nus_dma_constraints_valid(const nus_dma_constraints *constraints) {
    if (constraints == NULL) return 0;
    if (constraints->length == 0u ||
        constraints->length > NUS_DMA_MAX_ALLOCATION_BYTES) return 0;
    if (!nus_is_power_of_two_u32(constraints->alignment)) return 0;
    if (constraints->boundary != 0u &&
        !nus_is_power_of_two_u32(constraints->boundary)) return 0;
    if (constraints->boundary != 0u &&
        constraints->length > constraints->boundary) return 0;
    return 1;
}

static int nus_dma_buffer_is_empty(const nus_dma_buffer *buffer) {
    return buffer->physical_address == 0u &&
           buffer->virtual_address == (uintptr_t)0u &&
           buffer->length == 0u &&
           buffer->allocator_token == NULL;
}

static int nus_dma_buffer_valid(const nus_dma_constraints *constraints,
                                const nus_dma_buffer *buffer) {
    uint64_t last_address;
    uint64_t first_boundary;
    uint64_t last_boundary;

    if (buffer->physical_address == 0u ||
        buffer->virtual_address == (uintptr_t)0u) return 0;
    if (buffer->length != constraints->length) return 0;
    if ((buffer->virtual_address &
         (uintptr_t)(constraints->alignment - 1u)) != 0u) return 0;
    if ((buffer->physical_address &
         (uint64_t)(constraints->alignment - 1u)) != 0u) return 0;
    if ((uint64_t)(buffer->length - 1u) >
        UINT64_MAX - buffer->physical_address) return 0;

    last_address = buffer->physical_address +
                   (uint64_t)(buffer->length - 1u);
    if (last_address > constraints->max_physical_address) return 0;

    if (constraints->boundary != 0u) {
        first_boundary = buffer->physical_address / constraints->boundary;
        last_boundary = last_address / constraints->boundary;
        if (first_boundary != last_boundary) return 0;
    }
    return 1;
}

int nus_dma_buffer_acquire(const nus_dma_constraints *constraints,
                           nus_dma_allocate_fn allocate,
                           nus_dma_release_fn release,
                           void *context,
                           nus_dma_buffer *buffer) {
    int allocation_result;

    if (buffer == NULL) return -1;
    buffer->physical_address = 0u;
    buffer->virtual_address = (uintptr_t)0u;
    buffer->length = 0u;
    buffer->allocator_token = NULL;

    if (!nus_dma_constraints_valid(constraints)) return -2;
    if (allocate == NULL || release == NULL) return -3;

    allocation_result = allocate(context, constraints->length,
                                 constraints->alignment,
                                 constraints->max_physical_address, buffer);
    if (allocation_result != 0) {
        /* A failing allocator owns cleanup of any partial allocation. */
        if (!nus_dma_buffer_is_empty(buffer)) {
            release(context, buffer);
            if (!nus_dma_buffer_is_empty(buffer)) return -6;
        }
        return -4;
    }

    if (!nus_dma_buffer_valid(constraints, buffer)) {
        release(context, buffer);
        /* Preserve failed-cleanup metadata for diagnosis or recovery. */
        if (!nus_dma_buffer_is_empty(buffer)) return -6;
        return -5;
    }
    return 0;
}

int nus_dma_buffers_disjoint(const nus_dma_buffer *first,
                             const nus_dma_buffer *second) {
    uint64_t first_physical_last;
    uint64_t second_physical_last;
    uintptr_t first_virtual_last;
    uintptr_t second_virtual_last;

    if (first == NULL || second == NULL ||
        first->physical_address == 0u || second->physical_address == 0u ||
        first->virtual_address == (uintptr_t)0u ||
        second->virtual_address == (uintptr_t)0u ||
        first->length == 0u || second->length == 0u) return -1;
    if ((uint64_t)(first->length - 1u) >
            UINT64_MAX - first->physical_address ||
        (uint64_t)(second->length - 1u) >
            UINT64_MAX - second->physical_address ||
        (uintptr_t)(first->length - 1u) >
            UINTPTR_MAX - first->virtual_address ||
        (uintptr_t)(second->length - 1u) >
            UINTPTR_MAX - second->virtual_address) return -1;

    first_physical_last = first->physical_address + first->length - 1u;
    second_physical_last = second->physical_address + second->length - 1u;
    first_virtual_last = first->virtual_address + first->length - 1u;
    second_virtual_last = second->virtual_address + second->length - 1u;

    if (first->physical_address <= second_physical_last &&
        second->physical_address <= first_physical_last) return 0;
    if (first->virtual_address <= second_virtual_last &&
        second->virtual_address <= first_virtual_last) return 0;
    return 1;
}

int nus_dma_buffer_release(nus_dma_release_fn release,
                           void *context,
                           nus_dma_buffer *buffer) {
    if (release == NULL || buffer == NULL) return -1;
    if (nus_dma_buffer_is_empty(buffer)) return 0;
    if (buffer->physical_address == 0u ||
        buffer->virtual_address == (uintptr_t)0u ||
        buffer->length == 0u || buffer->allocator_token == NULL) return -2;

    release(context, buffer);
    return nus_dma_buffer_is_empty(buffer) ? 0 : -3;
}
