/* SPDX-License-Identifier: Apache-2.0 */
#include "bootstrap-dma-buffer.h"
#include <stddef.h>
#include <stdint.h>
#define NUS_BOOT_DMA_PAGE UINT64_C(4096)
static uint64_t frame_count(uint32_t length) {
    return ((uint64_t)length + NUS_BOOT_DMA_PAGE - 1u) / NUS_BOOT_DMA_PAGE;
}
static int release_frames(nus_x86_64_bootstrap_dma_allocator *a,
                          uint64_t base, uint64_t count) {
    uint64_t i;
    int result = 0;

    /*
     * Attempt every release even after one failure. A failed PMM release
     * faults the allocator closed, but must not prevent later frames in the
     * same owned run from being returned to the PMM.
     */
    for (i = 0u; i < count; ++i) {
        uint64_t offset = i * NUS_BOOT_DMA_PAGE;
        if (base > UINT64_MAX - offset ||
            a->release_frame(base + offset) != 1u) {
            a->faulted = 1u;
            result = -1;
        }
    }
    return result;
}
int nus_x86_64_bootstrap_dma_allocator_init(
    nus_x86_64_bootstrap_dma_allocator *a,
    nus_x86_64_bootstrap_pmm_allocate_fn allocate_frame,
    nus_x86_64_bootstrap_pmm_release_fn release_frame,
    const nus_x86_64_bootstrap_direct_map *direct_map) {
    if (a == NULL || allocate_frame == NULL || release_frame == NULL ||
        direct_map == NULL) return -1;
    if (a->initialized == 1u || a->faulted != 0u) return -2;
    if (direct_map->physical_limit < NUS_BOOT_DMA_PAGE ||
        direct_map->virtual_base == 0u) return -3;
    a->allocate_frame = allocate_frame;
    a->release_frame = release_frame;
    a->direct_map = direct_map;
    a->initialized = 1u;
    a->faulted = 0u;
    return 0;
}
int nus_x86_64_bootstrap_dma_allocate(
    void *context, uint32_t length, uint32_t alignment,
    uint64_t max_physical_address, nus_dma_buffer *buffer) {
    nus_x86_64_bootstrap_dma_allocator *a =
        (nus_x86_64_bootstrap_dma_allocator *)context;
    uint64_t count, bytes, limit, base = 0u, allocated = 0u, i, physical;
    uintptr_t virtual_address = (uintptr_t)0u;

    if (buffer == NULL) return -1;
    buffer->physical_address = 0u;
    buffer->virtual_address = (uintptr_t)0u;
    buffer->length = 0u;
    buffer->allocator_token = NULL;
    if (a == NULL || a->initialized != 1u || a->faulted != 0u ||
        a->allocate_frame == NULL || a->release_frame == NULL ||
        a->direct_map == NULL) return -2;
    if (length == 0u || length > NUS_DMA_MAX_ALLOCATION_BYTES ||
        alignment == 0u || (alignment & (alignment - 1u)) != 0u)
        return -3;

    count = frame_count(length);
    bytes = count * NUS_BOOT_DMA_PAGE;
    limit = a->direct_map->physical_limit - 1u;
    if (max_physical_address < limit) limit = max_physical_address;

    for (i = 0u; i < count; ++i) {
        physical = a->allocate_frame();
        if (physical == 0u) {
            if (allocated != 0u) (void)release_frames(a, base, allocated);
            return -4;
        }
        if (i == 0u) base = physical;
        if ((physical & (NUS_BOOT_DMA_PAGE - 1u)) != 0u ||
            physical > limit ||
            (i == 0u && (physical & (uint64_t)(alignment - 1u)) != 0u) ||
            (i != 0u && physical != base + i * NUS_BOOT_DMA_PAGE)) {
            if (a->release_frame(physical) != 1u) a->faulted = 1u;
            if (allocated != 0u) (void)release_frames(a, base, allocated);
            return -4;
        }
        ++allocated;
    }

    if (bytes - 1u > limit - base) {
        (void)release_frames(a, base, allocated);
        return -4;
    }
    if (nus_x86_64_bootstrap_direct_map_resolve_range(
            a->direct_map, base, bytes, alignment, &virtual_address) != 0 ||
        virtual_address == (uintptr_t)0u) {
        (void)release_frames(a, base, allocated);
        return -5;
    }

    buffer->physical_address = base;
    buffer->virtual_address = virtual_address;
    buffer->length = length;
    buffer->allocator_token = a;
    return 0;
}

void nus_x86_64_bootstrap_dma_release(void *context, nus_dma_buffer *buffer) {
    nus_x86_64_bootstrap_dma_allocator *a =
        (nus_x86_64_bootstrap_dma_allocator *)context;
    uintptr_t expected = (uintptr_t)0u;
    uint64_t count, bytes;
    if (a == NULL || buffer == NULL) return;
    if (a->initialized != 1u || a->faulted != 0u ||
        buffer->allocator_token != a || buffer->physical_address == 0u ||
        buffer->virtual_address == (uintptr_t)0u || buffer->length == 0u ||
        buffer->length > NUS_DMA_MAX_ALLOCATION_BYTES) {
        a->faulted = 1u;
        return;
    }
    count = frame_count(buffer->length);
    bytes = count * NUS_BOOT_DMA_PAGE;
    if (nus_x86_64_bootstrap_direct_map_resolve_range(
            a->direct_map, buffer->physical_address, bytes,
            NUS_BOOT_DMA_PAGE, &expected) != 0 ||
        expected != buffer->virtual_address) {
        a->faulted = 1u;
        return;
    }
    if (release_frames(a, buffer->physical_address, count) != 0) return;
    buffer->physical_address = 0u;
    buffer->virtual_address = (uintptr_t)0u;
    buffer->length = 0u;
    buffer->allocator_token = NULL;
}
