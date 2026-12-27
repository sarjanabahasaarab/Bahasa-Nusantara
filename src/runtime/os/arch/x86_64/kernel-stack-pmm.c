/* SPDX-License-Identifier: Apache-2.0 */
#include "kernel-stack-pmm.h"

static void zero_bytes(void *memory, size_t length)
{
    unsigned char *bytes = (unsigned char *)memory;
    size_t i;
    for (i = 0u; i < length; ++i) bytes[i] = 0u;
}

static int canonical_higher_half(uint64_t address)
{
    return (address >> 48) == UINT64_C(0xFFFF) &&
           ((address >> 47) & 1u) != 0u;
}

static int valid_stack_range(uint64_t base, size_t page_count)
{
    uint64_t bytes;
    uint64_t end;
    const uint64_t arena_base = NUS_X86_64_KERNEL_STACK_HIGHER_HALF;
    const uint64_t arena_size = NUS_X86_64_VA_KERNEL_STACK_SIZE;
    const uint64_t arena_end = arena_base + arena_size;

    if (page_count == 0u ||
        page_count > (size_t)(UINT64_MAX / NUS_X86_64_PT_PAGE_SIZE) ||
        (base & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u ||
        arena_size < 3u * NUS_X86_64_PT_PAGE_SIZE ||
        base < arena_base + NUS_X86_64_PT_PAGE_SIZE)
        return 0;

    bytes = (uint64_t)page_count * NUS_X86_64_PT_PAGE_SIZE;
    if (base > UINT64_MAX - bytes) return 0;
    end = base + bytes;
    if (end > UINT64_MAX - NUS_X86_64_PT_PAGE_SIZE ||
        end > arena_end - NUS_X86_64_PT_PAGE_SIZE)
        return 0;

    /* Both guard addresses and the usable stack must stay in the owned arena. */
    return canonical_higher_half(base - NUS_X86_64_PT_PAGE_SIZE) &&
           canonical_higher_half(base) &&
           canonical_higher_half(end) &&
           canonical_higher_half(end + NUS_X86_64_PT_PAGE_SIZE);
}

static int release_pages(nus_x86_64_kernel_stack_pmm_t *stack)
{
    size_t i = stack->page_count;
    int failed = 0;

    while (i != 0u) {
        uint64_t frame;
        uint64_t address;
        --i;
        frame = stack->frame_storage[i];
        if (frame == 0u) continue;

        address = stack->stack_base +
                  (uint64_t)i * NUS_X86_64_PT_PAGE_SIZE;
        if (stack->mapped_storage[i] != 0u) {
            if (nus_x86_64_pt_unmap_kernel_stack_page(
                    stack->page_table, stack->pml4_physical, address,
                    frame, stack->physical_address_bits) !=
                NUS_X86_64_PT_OK) {
                failed = 1;
                continue;
            }
            stack->mapped_storage[i] = 0u;
        }

        if (nusantara_os_pmm_free(stack->pmm, frame) !=
            NUSANTARA_OS_PMM_OK) {
            failed = 1;
            continue;
        }
        stack->frame_storage[i] = 0u;
    }

    if (failed != 0) return NUS_X86_64_KERNEL_STACK_CLEANUP_FAILURE;
    stack->page_count = 0u;
    stack->active = 0u;
    stack->stack_base = 0u;
    return NUS_X86_64_KERNEL_STACK_OK;
}

int nus_x86_64_kernel_stack_pmm_init(
    nus_x86_64_kernel_stack_pmm_t *stack,
    nusantara_os_physical_frame_allocator_t *pmm,
    const nus_x86_64_page_table_ops *page_table,
    uint64_t pml4_physical,
    uint8_t physical_address_bits,
    uint64_t *frame_storage,
    uint8_t *mapped_storage,
    size_t capacity)
{
    if (stack == 0 || pmm == 0 || page_table == 0 ||
        frame_storage == 0 || mapped_storage == 0 || capacity == 0u ||
        capacity > SIZE_MAX / sizeof(*frame_storage) ||
        pmm->initialized == 0u ||
        page_table->table_pointer == 0 ||
        page_table->allocate_table == 0 ||
        page_table->release_table == 0 ||
        page_table->invalidate_page_sync == 0 ||
        ((page_table->acquire_mutation_guard == 0) !=
         (page_table->release_mutation_guard == 0)) ||
        physical_address_bits < 12u || physical_address_bits > 52u ||
        pml4_physical == 0u ||
        (pml4_physical & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return NUS_X86_64_KERNEL_STACK_INVALID_ARGUMENT;

    /* The caller zero-initializes this object; never erase outstanding ownership. */
    if (stack->initialized != 0u && stack->page_count != 0u)
        return NUS_X86_64_KERNEL_STACK_BUSY;

    zero_bytes(stack, sizeof(*stack));
    zero_bytes(frame_storage, capacity * sizeof(*frame_storage));
    zero_bytes(mapped_storage, capacity * sizeof(*mapped_storage));
    stack->pmm = pmm;
    stack->page_table = page_table;
    stack->pml4_physical = pml4_physical;
    stack->physical_address_bits = physical_address_bits;
    stack->capacity = capacity;
    stack->frame_storage = frame_storage;
    stack->mapped_storage = mapped_storage;
    stack->initialized = 1u;
    return NUS_X86_64_KERNEL_STACK_OK;
}

int nus_x86_64_kernel_stack_pmm_map(
    nus_x86_64_kernel_stack_pmm_t *stack,
    uint64_t stack_base,
    size_t page_count)
{
    size_t i;

    if (stack == 0 || stack->initialized == 0u)
        return NUS_X86_64_KERNEL_STACK_INVALID_ARGUMENT;
    if (stack->active != 0u || stack->page_count != 0u)
        return NUS_X86_64_KERNEL_STACK_BUSY;
    if (!valid_stack_range(stack_base, page_count))
        return NUS_X86_64_KERNEL_STACK_INVALID_RANGE;
    if (page_count > stack->capacity)
        return NUS_X86_64_KERNEL_STACK_CAPACITY;

    /* Preflight both guard slots and every stack page before allocating any
     * PMM frame. The caller must serialize this manager with other address-
     * space mutations across the complete map/unmap operation. */
    {
        int guard_status = nus_x86_64_pt_check_page_unmapped(
            stack->page_table, stack->pml4_physical,
            stack_base - NUS_X86_64_PT_PAGE_SIZE,
            stack->physical_address_bits);
        if (guard_status == NUS_X86_64_PT_ALREADY_MAPPED)
            return NUS_X86_64_KERNEL_STACK_GUARD_CONFLICT;
        if (guard_status != NUS_X86_64_PT_OK)
            return NUS_X86_64_KERNEL_STACK_MAP_FAILURE;

        guard_status = nus_x86_64_pt_check_page_unmapped(
            stack->page_table, stack->pml4_physical,
            stack_base + (uint64_t)page_count * NUS_X86_64_PT_PAGE_SIZE,
            stack->physical_address_bits);
        if (guard_status == NUS_X86_64_PT_ALREADY_MAPPED)
            return NUS_X86_64_KERNEL_STACK_GUARD_CONFLICT;
        if (guard_status != NUS_X86_64_PT_OK)
            return NUS_X86_64_KERNEL_STACK_MAP_FAILURE;
    }

    for (i = 0u; i < page_count; ++i) {
        uint64_t address = stack_base +
                           (uint64_t)i * NUS_X86_64_PT_PAGE_SIZE;
        if (nus_x86_64_pt_check_page_unmapped(
                stack->page_table, stack->pml4_physical, address,
                stack->physical_address_bits) != NUS_X86_64_PT_OK)
            return NUS_X86_64_KERNEL_STACK_MAP_FAILURE;
    }

    stack->stack_base = stack_base;
    for (i = 0u; i < page_count; ++i) {
        uint64_t frame = 0u;
        uint64_t address = stack_base +
                           (uint64_t)i * NUS_X86_64_PT_PAGE_SIZE;

        if (nusantara_os_pmm_allocate(stack->pmm, &frame) !=
            NUSANTARA_OS_PMM_OK) {
            if (release_pages(stack) != NUS_X86_64_KERNEL_STACK_OK)
                return NUS_X86_64_KERNEL_STACK_CLEANUP_FAILURE;
            return NUS_X86_64_KERNEL_STACK_PMM_FAILURE;
        }

        stack->frame_storage[i] = frame;
        stack->mapped_storage[i] = 0u;
        stack->page_count = i + 1u;
        if (nus_x86_64_pt_map_kernel_stack_page(
                stack->page_table, stack->pml4_physical, address, frame,
                stack->physical_address_bits) != NUS_X86_64_PT_OK) {
            if (release_pages(stack) != NUS_X86_64_KERNEL_STACK_OK)
                return NUS_X86_64_KERNEL_STACK_CLEANUP_FAILURE;
            return NUS_X86_64_KERNEL_STACK_MAP_FAILURE;
        }
        stack->mapped_storage[i] = 1u;
    }

    stack->active = 1u;
    return NUS_X86_64_KERNEL_STACK_OK;
}

int nus_x86_64_kernel_stack_pmm_unmap(
    nus_x86_64_kernel_stack_pmm_t *stack)
{
    if (stack == 0 || stack->initialized == 0u)
        return NUS_X86_64_KERNEL_STACK_INVALID_ARGUMENT;
    if (stack->page_count == 0u) return NUS_X86_64_KERNEL_STACK_OK;
    return release_pages(stack);
}
