/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-window.h"
static int add_overflows(uint64_t a, uint64_t b)
{
    return a > UINT64_MAX - b;
}
static int overlaps(uint64_t a, uint64_t alen, uint64_t b, uint64_t blen)
{
    return a < b + blen && b < a + alen;
}
nusantara_arm64_framebuffer_window_status_t
nusantara_arm64_framebuffer_window_init(
    nusantara_arm64_framebuffer_window_t *window,
    uint64_t base, uint64_t length,
    nusantara_arm64_framebuffer_window_entry_t *entries,
    size_t capacity)
{
    size_t i;
    if (window == 0 || entries == 0 || capacity == 0u || length == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_INVALID_ARGUMENT;
    if ((base & (NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_PAGE_SIZE - 1u)) != 0u ||
        (length & (NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_PAGE_SIZE - 1u)) != 0u ||
        add_overflows(base, length) ||
        base + length > NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_LIMIT)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR;
    window->base = base;
    window->length = length;
    window->next_generation = 1u;
    window->entries = entries;
    window->capacity = capacity;
    for (i = 0u; i < capacity; ++i) {
        entries[i].base = 0u;
        entries[i].length = 0u;
        entries[i].generation = 0u;
        entries[i].active = 0;
    }
    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK;
}
nusantara_arm64_framebuffer_window_status_t
nusantara_arm64_framebuffer_window_allocate(
    nusantara_arm64_framebuffer_window_t *window,
    uint64_t byte_length,
    nusantara_arm64_framebuffer_window_lease_t *lease)
{
    uint64_t rounded, candidate, window_end;
    size_t free_slot = SIZE_MAX, i;
    int moved;
    if (lease != 0) {
        lease->base = 0u;
        lease->length = 0u;
        lease->generation = 0u;
        lease->slot = SIZE_MAX;
    }
    if (window == 0 || lease == 0 || window->entries == 0 ||
        window->capacity == 0u || byte_length == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_INVALID_ARGUMENT;
    if (byte_length > UINT64_MAX -
        (NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_PAGE_SIZE - 1u))
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR;
    rounded = (byte_length + NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_PAGE_SIZE - 1u) &
              ~(NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_PAGE_SIZE - 1u);
    if (add_overflows(window->base, window->length))
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR;
    window_end = window->base + window->length;
    if (rounded > window->length)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_EXHAUSTED;
    for (i = 0u; i < window->capacity; ++i) {
        if (!window->entries[i].active && free_slot == SIZE_MAX)
            free_slot = i;
    }
    if (free_slot == SIZE_MAX)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_EXHAUSTED;
    candidate = window->base;
    do {
        moved = 0;
        if (candidate > window_end || rounded > window_end - candidate)
            return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_EXHAUSTED;
        for (i = 0u; i < window->capacity; ++i) {
            const nusantara_arm64_framebuffer_window_entry_t *entry =
                &window->entries[i];
            if (entry->active && overlaps(candidate, rounded,
                                           entry->base, entry->length)) {
                if (add_overflows(entry->base, entry->length))
                    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR;
                candidate = entry->base + entry->length;
                moved = 1;
                break;
            }
        }
    } while (moved);
    if (candidate > window_end || rounded > window_end - candidate)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_EXHAUSTED;
    if (window->next_generation == 0u)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_RANGE_ERROR;
    window->entries[free_slot].base = candidate;
    window->entries[free_slot].length = rounded;
    window->entries[free_slot].generation = window->next_generation;
    window->entries[free_slot].active = 1;
    lease->base = candidate;
    lease->length = rounded;
    lease->generation = window->next_generation;
    lease->slot = free_slot;
    ++window->next_generation;
    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK;
}
nusantara_arm64_framebuffer_window_status_t
nusantara_arm64_framebuffer_window_release(
    nusantara_arm64_framebuffer_window_t *window,
    nusantara_arm64_framebuffer_window_lease_t *lease)
{
    nusantara_arm64_framebuffer_window_entry_t *entry;
    if (window == 0 || lease == 0 || window->entries == 0 ||
        lease->slot >= window->capacity)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_INVALID_ARGUMENT;
    entry = &window->entries[lease->slot];
    if (!entry->active || entry->base != lease->base ||
        entry->length != lease->length ||
        entry->generation != lease->generation)
        return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_STALE_LEASE;
    entry->active = 0;
    entry->base = 0u;
    entry->length = 0u;
    entry->generation = 0u;
    lease->base = 0u;
    lease->length = 0u;
    lease->generation = 0u;
    lease->slot = SIZE_MAX;
    return NUSANTARA_ARM64_FRAMEBUFFER_WINDOW_OK;
}
