/* SPDX-License-Identifier: Apache-2.0 */
#include "mmio-virtual-address.h"

static int is_power_of_two(uint64_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int canonical_48(uint64_t address)
{
    uint64_t upper = address >> 48;
    uint64_t sign = (address >> 47) & 1u;
    return sign != 0u ? upper == UINT64_C(0xFFFF) : upper == 0u;
}

static int valid_canonical_range(uint64_t base, uint64_t size)
{
    uint64_t last;
    if (size == 0u || size > UINT64_MAX - base)
        return 0;
    last = base + size - 1u;
    return canonical_48(base) && canonical_48(last) &&
           ((base >> 47) & 1u) == ((last >> 47) & 1u);
}

static int align_up(uint64_t value, uint64_t alignment, uint64_t *result)
{
    uint64_t remainder;
    uint64_t addition;
    if (result == 0 || !is_power_of_two(alignment))
        return -1;
    remainder = value & (alignment - 1u);
    addition = remainder == 0u ? 0u : alignment - remainder;
    if (addition > UINT64_MAX - value)
        return -1;
    *result = value + addition;
    return 0;
}

static int overlaps(uint64_t a_base, uint64_t a_size,
                    uint64_t b_base, uint64_t b_size)
{
    uint64_t a_last = a_base + a_size - 1u;
    uint64_t b_last = b_base + b_size - 1u;
    return a_base <= b_last && b_base <= a_last;
}

static int validate_manager(const nus_mmio_va_manager *manager)
{
    if (manager == 0 || manager->magic != NUS_MMIO_VA_STATE_MAGIC ||
        manager->lock == 0 || manager->unlock == 0 ||
        !valid_canonical_range(manager->arena_base,
                                  manager->arena_size) ||
        (manager->arena_base & (NUS_MMIO_VA_PAGE_SIZE - 1u)) != 0u ||
        (manager->arena_size & (NUS_MMIO_VA_PAGE_SIZE - 1u)) != 0u)
        return 0;
    return 1;
}

int nus_mmio_va_manager_init(
    nus_mmio_va_manager *manager,
    uint64_t arena_base,
    uint64_t arena_size,
    void *lock_context,
    nus_mmio_va_lock_fn lock,
    nus_mmio_va_unlock_fn unlock)
{
    unsigned int i;
    if (manager == 0 || lock == 0 || unlock == 0 ||
        !valid_canonical_range(arena_base, arena_size) ||
        (arena_base & (NUS_MMIO_VA_PAGE_SIZE - 1u)) != 0u ||
        (arena_size & (NUS_MMIO_VA_PAGE_SIZE - 1u)) != 0u)
        return NUS_MMIO_VA_INVALID_ARGUMENT;
    if (manager->magic == NUS_MMIO_VA_STATE_MAGIC)
        return NUS_MMIO_VA_ALREADY_INITIALIZED;

    manager->arena_base = arena_base;
    manager->arena_size = arena_size;
    manager->generation = 0u;
    manager->lock_context = lock_context;
    manager->lock = lock;
    manager->unlock = unlock;
    for (i = 0u; i < NUS_MMIO_VA_MAX_RESERVATIONS; ++i) {
        manager->reservations[i].base = 0u;
        manager->reservations[i].size = 0u;
        manager->reservations[i].generation = 0u;
        manager->reservations[i].active = 0u;
    }
    manager->magic = NUS_MMIO_VA_STATE_MAGIC;
    return NUS_MMIO_VA_OK;
}

int nus_mmio_va_reserve(
    nus_mmio_va_manager *manager,
    uint64_t size,
    uint64_t alignment,
    nus_mmio_va_handle *handle)
{
    uint64_t candidate;
    uint64_t arena_end;
    unsigned int free_slot = NUS_MMIO_VA_MAX_RESERVATIONS;
    unsigned int i;

    if (handle != 0) {
        handle->base = 0u;
        handle->size = 0u;
        handle->generation = 0u;
        handle->slot = 0u;
    }
    if (!validate_manager(manager) || handle == 0 || size == 0u ||
        (size & (NUS_MMIO_VA_PAGE_SIZE - 1u)) != 0u ||
        !is_power_of_two(alignment) || alignment < NUS_MMIO_VA_PAGE_SIZE)
        return NUS_MMIO_VA_INVALID_ARGUMENT;
    if (manager->lock(manager->lock_context) != 0)
        return NUS_MMIO_VA_LOCK_FAILURE;

    if (!valid_canonical_range(manager->arena_base,
                                   manager->arena_size)) {
        manager->unlock(manager->lock_context);
        return NUS_MMIO_VA_CORRUPT_STATE;
    }
    arena_end = manager->arena_base + manager->arena_size;
    for (i = 0u; i < NUS_MMIO_VA_MAX_RESERVATIONS; ++i) {
        nus_mmio_va_reservation *entry = &manager->reservations[i];
        unsigned int j;
        if (entry->active == 0u) {
            if (free_slot == NUS_MMIO_VA_MAX_RESERVATIONS)
                free_slot = i;
            continue;
        }
        if (entry->active != 1u || entry->size == 0u ||
            !valid_canonical_range(entry->base, entry->size) ||
            entry->base < manager->arena_base ||
            entry->base + entry->size > arena_end) {
            manager->unlock(manager->lock_context);
            return NUS_MMIO_VA_CORRUPT_STATE;
        }
        for (j = 0u; j < i; ++j) {
            const nus_mmio_va_reservation *prior = &manager->reservations[j];
            if (prior->active == 1u &&
                overlaps(entry->base, entry->size, prior->base, prior->size)) {
                manager->unlock(manager->lock_context);
                return NUS_MMIO_VA_CORRUPT_STATE;
            }
        }
    }
    if (free_slot == NUS_MMIO_VA_MAX_RESERVATIONS) {
        manager->unlock(manager->lock_context);
        return NUS_MMIO_VA_NO_SPACE;
    }

    if (align_up(manager->arena_base, alignment, &candidate) != 0) {
        manager->unlock(manager->lock_context);
        return NUS_MMIO_VA_NO_SPACE;
    }
    while (candidate < arena_end && size <= arena_end - candidate) {
        uint64_t next_candidate = candidate;
        int collision = 0;
        for (i = 0u; i < NUS_MMIO_VA_MAX_RESERVATIONS; ++i) {
            const nus_mmio_va_reservation *entry =
                &manager->reservations[i];
            if (entry->active != 0u &&
                overlaps(candidate, size, entry->base, entry->size)) {
                uint64_t after = entry->base + entry->size;
                if (after > next_candidate)
                    next_candidate = after;
                collision = 1;
            }
        }
        if (!collision) {
            nus_mmio_va_reservation *entry =
                &manager->reservations[free_slot];
            uint64_t generation = manager->generation + 1u;
            if (generation == 0u)
                generation = 1u;
            manager->generation = generation;
            entry->base = candidate;
            entry->size = size;
            entry->generation = generation;
            entry->active = 1u;
            handle->base = candidate;
            handle->size = size;
            handle->generation = generation;
            handle->slot = (uint16_t)free_slot;
            manager->unlock(manager->lock_context);
            return NUS_MMIO_VA_OK;
        }
        if (align_up(next_candidate, alignment, &candidate) != 0)
            break;
    }

    manager->unlock(manager->lock_context);
    return NUS_MMIO_VA_NO_SPACE;
}

int nus_mmio_va_release(
    nus_mmio_va_manager *manager,
    const nus_mmio_va_handle *handle)
{
    nus_mmio_va_reservation *entry;
    if (!validate_manager(manager) || handle == 0 ||
        handle->slot >= NUS_MMIO_VA_MAX_RESERVATIONS ||
        handle->base == 0u || handle->size == 0u ||
        handle->generation == 0u)
        return NUS_MMIO_VA_INVALID_HANDLE;
    if (manager->lock(manager->lock_context) != 0)
        return NUS_MMIO_VA_LOCK_FAILURE;

    entry = &manager->reservations[handle->slot];
    if (entry->active != 1u || entry->base != handle->base ||
        entry->size != handle->size ||
        entry->generation != handle->generation) {
        manager->unlock(manager->lock_context);
        return NUS_MMIO_VA_INVALID_HANDLE;
    }
    entry->base = 0u;
    entry->size = 0u;
    entry->generation = 0u;
    entry->active = 0u;
    manager->unlock(manager->lock_context);
    return NUS_MMIO_VA_OK;
}
