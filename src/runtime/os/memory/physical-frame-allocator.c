/* SPDX-License-Identifier: Apache-2.0
 * NUSANTARA OS — Physical Frame Allocator (Phase 97).
 */
#include "physical-frame-allocator.h"

#define PMM_U64_LIMIT UINT64_MAX

/* Two-bit states: 00 free, 01 allocated, 10 reserved, 11 invalid. */
static uint8_t frame_state(const nusantara_os_physical_frame_allocator_t *a,
                           uint64_t index) {
    const unsigned shift = (unsigned)((index & 3u) * 2u);
    return (uint8_t)((a->state_map[index >> 2] >> shift) & 3u);
}

static void set_frame_state(nusantara_os_physical_frame_allocator_t *a,
                            uint64_t index, uint8_t state) {
    const unsigned shift = (unsigned)((index & 3u) * 2u);
    const uint8_t mask = (uint8_t)(3u << shift);
    a->state_map[index >> 2] = (uint8_t)(
        (a->state_map[index >> 2] & (uint8_t)~mask) |
        (uint8_t)(state << shift));
}

static int valid_allocator(const nusantara_os_physical_frame_allocator_t *a) {
    return a && a->initialized && a->state_map && a->extents;
}

static uint64_t extent_frames(const nusantara_os_memory_extent_t *e) {
    return e->length / NUSANTARA_OS_PAGE_SIZE;
}

static int locate_frame(const nusantara_os_physical_frame_allocator_t *a,
                        uint64_t address, uint64_t *global_index) {
    uint64_t first = 0u;
    size_t i;
    if (!valid_allocator(a) || !global_index ||
        address % NUSANTARA_OS_PAGE_SIZE != 0u) return 0;
    for (i = 0; i < a->extent_count; ++i) {
        const nusantara_os_memory_extent_t *e = &a->extents[i];
        const uint64_t end = e->base + e->length;
        if (address >= e->base && address < end) {
            *global_index = first + (address - e->base) / NUSANTARA_OS_PAGE_SIZE;
            return 1;
        }
        first += extent_frames(e);
    }
    return 0;
}

static int address_for_index(const nusantara_os_physical_frame_allocator_t *a,
                             uint64_t index, uint64_t *address) {
    uint64_t first = 0u;
    size_t i;
    if (!valid_allocator(a) || !address || index >= a->total_frames) return 0;
    for (i = 0; i < a->extent_count; ++i) {
        const uint64_t count = extent_frames(&a->extents[i]);
        if (index >= first && index - first < count) {
            *address = a->extents[i].base +
                (index - first) * NUSANTARA_OS_PAGE_SIZE;
            return 1;
        }
        first += count;
    }
    return 0;
}

nusantara_os_pmm_status_t nusantara_os_pmm_init(
    nusantara_os_physical_frame_allocator_t *a,
    const nusantara_os_memory_extent_t *extents,
    size_t extent_count, uint8_t *state_map, size_t state_map_bytes) {
    uint64_t total = 0u;
    uint64_t previous_end = 0u;
    size_t required;
    size_t i;
    if (!a) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    a->initialized = 0u;
    a->guard_context = 0;
    a->guard_acquire = 0;
    a->guard_release = 0;
    if (!extents || extent_count == 0u || !state_map)
        return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    for (i = 0; i < extent_count; ++i) {
        const uint64_t base = extents[i].base;
        const uint64_t length = extents[i].length;
        uint64_t frames;
        if (length == 0u || base % NUSANTARA_OS_PAGE_SIZE != 0u ||
            length % NUSANTARA_OS_PAGE_SIZE != 0u ||
            base > PMM_U64_LIMIT - length)
            return NUSANTARA_OS_PMM_INVALID_EXTENT;
        if (i != 0u && base < previous_end) return NUSANTARA_OS_PMM_OVERLAP;
        frames = length / NUSANTARA_OS_PAGE_SIZE;
        if (total > UINT64_MAX - frames) return NUSANTARA_OS_PMM_OVERFLOW;
        total += frames;
        previous_end = base + length;
    }
    if (total / 4u > (uint64_t)SIZE_MAX) return NUSANTARA_OS_PMM_OVERFLOW;
    required = (size_t)(total / 4u + ((total % 4u) != 0u ? 1u : 0u));
    if (state_map_bytes < required) return NUSANTARA_OS_PMM_BITMAP_TOO_SMALL;
    a->extents = extents;
    a->extent_count = extent_count;
    a->state_map = state_map;
    a->state_map_bytes = state_map_bytes;
    a->total_frames = total;
    a->free_frames = total;
    for (i = 0; i < required; ++i) state_map[i] = 0u;
    a->initialized = 1u;
    return NUSANTARA_OS_PMM_OK;
}

static nusantara_os_pmm_status_t pmm_reserve_unlocked(
    nusantara_os_physical_frame_allocator_t *a, uint64_t base, uint64_t length) {
    uint64_t first_index, last_index, cursor;
    if (!valid_allocator(a) || length == 0u ||
        base % NUSANTARA_OS_PAGE_SIZE != 0u ||
        length % NUSANTARA_OS_PAGE_SIZE != 0u ||
        base > UINT64_MAX - length) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    if (!locate_frame(a, base, &first_index)) return NUSANTARA_OS_PMM_NOT_MANAGED;
    if (!locate_frame(a, base + length - NUSANTARA_OS_PAGE_SIZE, &last_index) ||
        last_index < first_index ||
        last_index - first_index + 1u != length / NUSANTARA_OS_PAGE_SIZE)
        return NUSANTARA_OS_PMM_NOT_MANAGED;
    for (cursor = first_index; cursor <= last_index; ++cursor)
        if (frame_state(a, cursor) == 1u)
            return NUSANTARA_OS_PMM_ALREADY_ALLOCATED;
    for (cursor = first_index; cursor <= last_index; ++cursor) {
        if (frame_state(a, cursor) == 0u) {
            set_frame_state(a, cursor, 2u);
            --a->free_frames;
        }
    }
    return NUSANTARA_OS_PMM_OK;
}

static nusantara_os_pmm_status_t pmm_allocate_unlocked(
    nusantara_os_physical_frame_allocator_t *a, uint64_t *physical_address) {
    uint64_t i;
    if (!valid_allocator(a) || !physical_address) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    if (a->free_frames == 0u) return NUSANTARA_OS_PMM_OUT_OF_MEMORY;
    for (i = 0u; i < a->total_frames; ++i) {
        uint64_t address;
        if (frame_state(a, i) == 0u && address_for_index(a, i, &address)) {
            set_frame_state(a, i, 1u);
            --a->free_frames;
            *physical_address = address;
            return NUSANTARA_OS_PMM_OK;
        }
    }
    return NUSANTARA_OS_PMM_OUT_OF_MEMORY;
}

static nusantara_os_pmm_status_t pmm_allocate_contiguous_unlocked(
    nusantara_os_physical_frame_allocator_t *a, uint64_t count,
    uint64_t *physical_address) {
    uint64_t i, run = 0u, start = 0u, previous = 0u;
    if (!valid_allocator(a) || !physical_address || count == 0u)
        return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    if (count > a->free_frames) return NUSANTARA_OS_PMM_OUT_OF_MEMORY;
    for (i = 0u; i < a->total_frames; ++i) {
        uint64_t address;
        if (frame_state(a, i) != 0u || !address_for_index(a, i, &address) ||
            (run != 0u && address != previous + NUSANTARA_OS_PAGE_SIZE))
            run = 0u;
        if (frame_state(a, i) == 0u && address_for_index(a, i, &address)) {
            if (run == 0u) start = i;
            ++run;
            previous = address;
            if (run == count) {
                uint64_t j, result;
                (void)address_for_index(a, start, &result);
                for (j = start; j <= i; ++j) set_frame_state(a, j, 1u);
                a->free_frames -= count;
                *physical_address = result;
                return NUSANTARA_OS_PMM_OK;
            }
        }
    }
    return NUSANTARA_OS_PMM_OUT_OF_MEMORY;
}

static nusantara_os_pmm_status_t pmm_allocate_dma_unlocked(
    nusantara_os_physical_frame_allocator_t *a,
    uint64_t count, uint64_t alignment_bytes, uint64_t boundary_bytes,
    uint64_t max_physical_address, uint64_t *physical_address) {
    uint64_t i, allocation_bytes;
    if (!valid_allocator(a) || !physical_address || count == 0u ||
        alignment_bytes == 0u ||
        (alignment_bytes & (alignment_bytes - 1u)) != 0u ||
        (boundary_bytes != 0u &&
         (boundary_bytes & (boundary_bytes - 1u)) != 0u) ||
        count > UINT64_MAX / NUSANTARA_OS_PAGE_SIZE)
        return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    allocation_bytes = count * NUSANTARA_OS_PAGE_SIZE;
    if (boundary_bytes != 0u && allocation_bytes > boundary_bytes)
        return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    if (count > a->free_frames) return NUSANTARA_OS_PMM_OUT_OF_MEMORY;
    for (i = 0u; i < a->total_frames && count <= a->total_frames - i; ++i) {
        uint64_t start_address, end_address, j;
        int suitable = 1;
        if (frame_state(a, i) != 0u ||
            !address_for_index(a, i, &start_address) ||
            (start_address & (alignment_bytes - 1u)) != 0u ||
            allocation_bytes - 1u > UINT64_MAX - start_address)
            continue;
        end_address = start_address + allocation_bytes - 1u;
        if (end_address > max_physical_address) continue;
        if (boundary_bytes != 0u &&
            start_address / boundary_bytes != end_address / boundary_bytes)
            continue;
        for (j = 1u; j < count; ++j) {
            uint64_t next_address;
            if (frame_state(a, i + j) != 0u ||
                !address_for_index(a, i + j, &next_address) ||
                next_address != start_address + j * NUSANTARA_OS_PAGE_SIZE) {
                suitable = 0;
                break;
            }
        }
        if (!suitable) continue;
        for (j = 0u; j < count; ++j) set_frame_state(a, i + j, 1u);
        a->free_frames -= count;
        *physical_address = start_address;
        return NUSANTARA_OS_PMM_OK;
    }
    return NUSANTARA_OS_PMM_OUT_OF_MEMORY;
}

static nusantara_os_pmm_status_t pmm_free_unlocked(
    nusantara_os_physical_frame_allocator_t *a, uint64_t address) {
    uint64_t index;
    if (!valid_allocator(a)) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    if (!locate_frame(a, address, &index)) return NUSANTARA_OS_PMM_NOT_MANAGED;
    if (frame_state(a, index) == 2u) return NUSANTARA_OS_PMM_RESERVED_FRAME;
    if (frame_state(a, index) != 1u) return NUSANTARA_OS_PMM_ALREADY_ALLOCATED;
    set_frame_state(a, index, 0u);
    ++a->free_frames;
    return NUSANTARA_OS_PMM_OK;
}

static nusantara_os_pmm_status_t pmm_free_contiguous_unlocked(
    nusantara_os_physical_frame_allocator_t *a,
    uint64_t physical_address, uint64_t count) {
    uint64_t first_index, last_index, i;
    uint64_t byte_length;

    if (!valid_allocator(a) || count == 0u ||
        count > UINT64_MAX / NUSANTARA_OS_PAGE_SIZE)
        return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    byte_length = count * NUSANTARA_OS_PAGE_SIZE;
    if (physical_address > UINT64_MAX - byte_length)
        return NUSANTARA_OS_PMM_OVERFLOW;
    if (!locate_frame(a, physical_address, &first_index))
        return NUSANTARA_OS_PMM_NOT_MANAGED;
    if (!locate_frame(a, physical_address + byte_length -
                      NUSANTARA_OS_PAGE_SIZE, &last_index) ||
        last_index < first_index || last_index - first_index + 1u != count)
        return NUSANTARA_OS_PMM_NOT_MANAGED;

    /* Validate the entire run before committing any free operation. */
    for (i = first_index; i <= last_index; ++i) {
        const uint8_t state = frame_state(a, i);
        if (state == 2u) return NUSANTARA_OS_PMM_RESERVED_FRAME;
        if (state != 1u) return NUSANTARA_OS_PMM_ALREADY_ALLOCATED;
    }
    for (i = first_index; i <= last_index; ++i)
        set_frame_state(a, i, 0u);
    a->free_frames += count;
    return NUSANTARA_OS_PMM_OK;
}

static uint64_t pmm_total_frames_unlocked(
    const nusantara_os_physical_frame_allocator_t *a) {
    return valid_allocator(a) ? a->total_frames : 0u;
}

static uint64_t pmm_free_frames_unlocked(
    const nusantara_os_physical_frame_allocator_t *a) {
    return valid_allocator(a) ? a->free_frames : 0u;
}


/* The guard is configured during single-CPU bootstrap, before AP startup.
 * Platform callbacks must provide one shared lock and local IRQ save/restore. */
static int pmm_guard_enter(nusantara_os_physical_frame_allocator_t *a, uintptr_t *token) {
    if (!valid_allocator(a) || token == 0) return -2;
    *token = (uintptr_t)0;
    if (a->guard_acquire == 0 && a->guard_release == 0) return 0;
    if (a->guard_acquire == 0 || a->guard_release == 0) return -1;
    return a->guard_acquire(a->guard_context, token) == 0 ? 0 : -1;
}

static void pmm_guard_leave(nusantara_os_physical_frame_allocator_t *a, uintptr_t token) {
    if (a != 0 && a->guard_release != 0)
        a->guard_release(a->guard_context, token);
}

nusantara_os_pmm_status_t nusantara_os_pmm_set_guard(
    nusantara_os_physical_frame_allocator_t *a, void *context,
    nusantara_os_pmm_guard_acquire_fn acquire,
    nusantara_os_pmm_guard_release_fn release) {
    if (!valid_allocator(a) || ((acquire == 0) != (release == 0)))
        return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    /* This setter is intentionally a bootstrap-only operation. Replacing a
     * live guard while other CPUs use the allocator is not supported. */
    if (a->guard_acquire != 0 || a->guard_release != 0)
        return NUSANTARA_OS_PMM_ALREADY_ALLOCATED;
    a->guard_context = context;
    a->guard_acquire = acquire;
    a->guard_release = release;
    return NUSANTARA_OS_PMM_OK;
}

nusantara_os_pmm_status_t nusantara_os_pmm_reserve(
    nusantara_os_physical_frame_allocator_t *a, uint64_t base, uint64_t length) {
    nusantara_os_pmm_status_t result;
    if (!valid_allocator(a)) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    uintptr_t guard_token = (uintptr_t)0;
    if (pmm_guard_enter(a, &guard_token) != 0) return NUSANTARA_OS_PMM_GUARD_FAILURE;
    result = pmm_reserve_unlocked(a, base, length);
    pmm_guard_leave(a, guard_token);
    return result;
}

nusantara_os_pmm_status_t nusantara_os_pmm_allocate(
    nusantara_os_physical_frame_allocator_t *a, uint64_t *address) {
    nusantara_os_pmm_status_t result;
    if (!valid_allocator(a)) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    uintptr_t guard_token = (uintptr_t)0;
    if (pmm_guard_enter(a, &guard_token) != 0) return NUSANTARA_OS_PMM_GUARD_FAILURE;
    result = pmm_allocate_unlocked(a, address);
    pmm_guard_leave(a, guard_token);
    return result;
}

nusantara_os_pmm_status_t nusantara_os_pmm_allocate_contiguous(
    nusantara_os_physical_frame_allocator_t *a, uint64_t count, uint64_t *address) {
    nusantara_os_pmm_status_t result;
    if (!valid_allocator(a)) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    uintptr_t guard_token = (uintptr_t)0;
    if (pmm_guard_enter(a, &guard_token) != 0) return NUSANTARA_OS_PMM_GUARD_FAILURE;
    result = pmm_allocate_contiguous_unlocked(a, count, address);
    pmm_guard_leave(a, guard_token);
    return result;
}

nusantara_os_pmm_status_t nusantara_os_pmm_allocate_dma(
    nusantara_os_physical_frame_allocator_t *a, uint64_t count,
    uint64_t alignment, uint64_t boundary, uint64_t maximum, uint64_t *address) {
    nusantara_os_pmm_status_t result;
    if (!valid_allocator(a)) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    uintptr_t guard_token = (uintptr_t)0;
    if (pmm_guard_enter(a, &guard_token) != 0) return NUSANTARA_OS_PMM_GUARD_FAILURE;
    result = pmm_allocate_dma_unlocked(a, count, alignment, boundary, maximum, address);
    pmm_guard_leave(a, guard_token);
    return result;
}

nusantara_os_pmm_status_t nusantara_os_pmm_free(
    nusantara_os_physical_frame_allocator_t *a, uint64_t address) {
    nusantara_os_pmm_status_t result;
    if (!valid_allocator(a)) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    uintptr_t guard_token = (uintptr_t)0;
    if (pmm_guard_enter(a, &guard_token) != 0) return NUSANTARA_OS_PMM_GUARD_FAILURE;
    result = pmm_free_unlocked(a, address);
    pmm_guard_leave(a, guard_token);
    return result;
}

nusantara_os_pmm_status_t nusantara_os_pmm_free_contiguous(
    nusantara_os_physical_frame_allocator_t *a, uint64_t address, uint64_t count) {
    nusantara_os_pmm_status_t result;
    if (!valid_allocator(a)) return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    uintptr_t guard_token = (uintptr_t)0;
    if (pmm_guard_enter(a, &guard_token) != 0) return NUSANTARA_OS_PMM_GUARD_FAILURE;
    result = pmm_free_contiguous_unlocked(a, address, count);
    pmm_guard_leave(a, guard_token);
    return result;
}

nusantara_os_pmm_status_t nusantara_os_pmm_get_frame_counts(
    nusantara_os_physical_frame_allocator_t *a,
    nusantara_os_pmm_frame_counts_t *counts) {
    nusantara_os_pmm_frame_counts_t snapshot;
    uintptr_t guard_token = (uintptr_t)0;
    if (counts == 0 || !valid_allocator(a))
        return NUSANTARA_OS_PMM_INVALID_ARGUMENT;
    if (pmm_guard_enter(a, &guard_token) != 0)
        return NUSANTARA_OS_PMM_GUARD_FAILURE;
    snapshot.total_frames = pmm_total_frames_unlocked(a);
    snapshot.free_frames = pmm_free_frames_unlocked(a);
    pmm_guard_leave(a, guard_token);
    *counts = snapshot;
    return NUSANTARA_OS_PMM_OK;
}

uint64_t nusantara_os_pmm_total_frames(
    const nusantara_os_physical_frame_allocator_t *a) {
    nusantara_os_pmm_frame_counts_t counts;
    nusantara_os_physical_frame_allocator_t *mutable_a =
        (nusantara_os_physical_frame_allocator_t *)(uintptr_t)a;
    if (nusantara_os_pmm_get_frame_counts(mutable_a, &counts) !=
        NUSANTARA_OS_PMM_OK)
        return 0u;
    return counts.total_frames;
}

uint64_t nusantara_os_pmm_free_frames(
    const nusantara_os_physical_frame_allocator_t *a) {
    nusantara_os_pmm_frame_counts_t counts;
    nusantara_os_physical_frame_allocator_t *mutable_a =
        (nusantara_os_physical_frame_allocator_t *)(uintptr_t)a;
    if (nusantara_os_pmm_get_frame_counts(mutable_a, &counts) !=
        NUSANTARA_OS_PMM_OK)
        return 0u;
    return counts.free_frames;
}
