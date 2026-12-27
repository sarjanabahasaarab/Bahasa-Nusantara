/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/kernel-stack-pmm.h"

#include <assert.h>
#include <stdio.h>

#define FAKE_ROOT_PHYSICAL UINT64_C(0x1000)
#define FAKE_TABLE_FIRST_PHYSICAL UINT64_C(0x2000)
#define FAKE_TABLE_COUNT 3u

typedef struct fake_page_tables {
    _Alignas(4096) uint64_t root[NUS_X86_64_PT_ENTRIES];
    _Alignas(4096) uint64_t children[FAKE_TABLE_COUNT][NUS_X86_64_PT_ENTRIES];
    uint8_t allocated[FAKE_TABLE_COUNT];
    unsigned int invalidations;
    unsigned int allocations;
    unsigned int releases;
} fake_page_tables;

static int fake_table_pointer(void *context, uint64_t physical,
                              uint64_t **entries)
{
    fake_page_tables *fake = (fake_page_tables *)context;
    unsigned int i;
    if (fake == 0 || entries == 0) return -1;
    *entries = 0;
    if (physical == FAKE_ROOT_PHYSICAL) {
        *entries = fake->root;
        return 0;
    }
    for (i = 0u; i < FAKE_TABLE_COUNT; ++i) {
        if (physical == FAKE_TABLE_FIRST_PHYSICAL +
                        (uint64_t)i * NUS_X86_64_PT_PAGE_SIZE &&
            fake->allocated[i] != 0u) {
            *entries = fake->children[i];
            return 0;
        }
    }
    return -1;
}

static int fake_allocate_table(void *context, uint64_t *physical,
                               uint64_t **entries)
{
    fake_page_tables *fake = (fake_page_tables *)context;
    unsigned int i;
    if (fake == 0 || physical == 0 || entries == 0) return -1;
    *physical = 0u;
    *entries = 0;
    for (i = 0u; i < FAKE_TABLE_COUNT; ++i) {
        if (fake->allocated[i] == 0u) {
            fake->allocated[i] = 1u;
            ++fake->allocations;
            *physical = FAKE_TABLE_FIRST_PHYSICAL +
                        (uint64_t)i * NUS_X86_64_PT_PAGE_SIZE;
            *entries = fake->children[i];
            for (unsigned int j = 0u; j < NUS_X86_64_PT_ENTRIES; ++j)
                fake->children[i][j] = 0u;
            return 0;
        }
    }
    return -1;
}

static int fake_release_table(void *context, uint64_t physical)
{
    fake_page_tables *fake = (fake_page_tables *)context;
    unsigned int i;
    if (fake == 0) return -1;
    for (i = 0u; i < FAKE_TABLE_COUNT; ++i) {
        if (physical == FAKE_TABLE_FIRST_PHYSICAL +
                        (uint64_t)i * NUS_X86_64_PT_PAGE_SIZE &&
            fake->allocated[i] != 0u) {
            fake->allocated[i] = 0u;
            ++fake->releases;
            return 0;
        }
    }
    return -1;
}

static int fake_invalidate_sync(void *context, uint64_t address)
{
    fake_page_tables *fake = (fake_page_tables *)context;
    (void)address;
    if (fake == 0) return -1;
    ++fake->invalidations;
    return 0;
}

static uint64_t *lookup_leaf(fake_page_tables *fake, uint64_t virtual_address)
{
    const unsigned int indexes[4] = {
        (unsigned int)((virtual_address >> 39) & 0x1FFu),
        (unsigned int)((virtual_address >> 30) & 0x1FFu),
        (unsigned int)((virtual_address >> 21) & 0x1FFu),
        (unsigned int)((virtual_address >> 12) & 0x1FFu)
    };
    uint64_t *table = fake->root;
    unsigned int level;
    for (level = 0u; level < 3u; ++level) {
        const uint64_t entry = table[indexes[level]];
        uint64_t physical;
        if ((entry & NUS_X86_64_PTE_PRESENT) == 0u) return 0;
        physical = entry & NUS_X86_64_PTE_ADDRESS_MASK;
        if (fake_table_pointer(fake, physical, &table) != 0) return 0;
    }
    return &table[indexes[3]];
}

int main(void)
{
    nusantara_os_physical_frame_allocator_t pmm = {0};
    const nusantara_os_memory_extent_t extent = {
        UINT64_C(0x100000), UINT64_C(0x4000)
    };
    uint8_t bitmap[1] = {0};
    nus_x86_64_page_table_ops ops = {0};
    nus_x86_64_kernel_stack_pmm_t stack = {0};
    fake_page_tables fake = {0};
    uint64_t frames[4] = {0};
    uint8_t mapped[4] = {0};
    const uint64_t valid_base = NUS_X86_64_VA_KERNEL_STACK_BASE + NUS_X86_64_PT_PAGE_SIZE;
    uint64_t *first_leaf;
    uint64_t *second_leaf;
    uint64_t *guard_below_leaf;
    uint64_t *guard_above_leaf;

    assert(nusantara_os_pmm_init(&pmm, &extent, 1u, bitmap,
                                  sizeof(bitmap)) == NUSANTARA_OS_PMM_OK);
    ops.context = &fake;
    ops.table_pointer = fake_table_pointer;
    ops.allocate_table = fake_allocate_table;
    ops.release_table = fake_release_table;
    ops.invalidate_page_sync = fake_invalidate_sync;

    assert(nus_x86_64_kernel_stack_pmm_init(
        &stack, &pmm, &ops, FAKE_ROOT_PHYSICAL, 48u,
        frames, mapped, 4u) == NUS_X86_64_KERNEL_STACK_OK);

    /* Invalid ranges and capacity must fail before consuming physical frames. */
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, UINT64_C(0x1000), 1u) ==
        NUS_X86_64_KERNEL_STACK_INVALID_RANGE);
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, valid_base + 1u, 1u) ==
        NUS_X86_64_KERNEL_STACK_INVALID_RANGE);
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, valid_base, 0u) ==
        NUS_X86_64_KERNEL_STACK_INVALID_RANGE);
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, UINT64_C(0xFFFFFFFFFFFFE000), 1u) ==
        NUS_X86_64_KERNEL_STACK_INVALID_RANGE);
    /* The upper guard must remain inside the dedicated stack arena. */
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, NUS_X86_64_VA_KERNEL_STACK_BASE +
                NUS_X86_64_VA_KERNEL_STACK_SIZE -
                NUS_X86_64_PT_PAGE_SIZE, 1u) ==
        NUS_X86_64_KERNEL_STACK_INVALID_RANGE);
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, valid_base, 5u) ==
        NUS_X86_64_KERNEL_STACK_CAPACITY);
    assert(nusantara_os_pmm_free_frames(&pmm) == 4u);

    /* A guard slot already mapped by another subsystem must reject the
     * stack before the PMM allocator consumes any frame. */
    assert(nus_x86_64_pt_map_mmio_page(
        &ops, FAKE_ROOT_PHYSICAL,
        valid_base - NUS_X86_64_PT_PAGE_SIZE,
        UINT64_C(0x200000), 48u) == NUS_X86_64_PT_OK);
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, valid_base, 2u) ==
        NUS_X86_64_KERNEL_STACK_GUARD_CONFLICT);
    assert(nusantara_os_pmm_free_frames(&pmm) == 4u);
    assert(nus_x86_64_pt_unmap_mmio_page(
        &ops, FAKE_ROOT_PHYSICAL,
        valid_base - NUS_X86_64_PT_PAGE_SIZE,
        UINT64_C(0x200000), 48u) == NUS_X86_64_PT_OK);

    /* Exercise real page-table map operations with two PMM-backed stack pages. */
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, valid_base, 2u) == NUS_X86_64_KERNEL_STACK_OK);
    assert(stack.active == 1u && stack.page_count == 2u);
    assert(nusantara_os_pmm_free_frames(&pmm) == 2u);
    assert(fake.allocations == 6u);
    assert(fake.invalidations == 7u);

    first_leaf = lookup_leaf(&fake, valid_base);
    second_leaf = lookup_leaf(&fake, valid_base + NUS_X86_64_PT_PAGE_SIZE);
    guard_below_leaf = lookup_leaf(&fake, valid_base - NUS_X86_64_PT_PAGE_SIZE);
    guard_above_leaf = lookup_leaf(&fake, valid_base + 2u * NUS_X86_64_PT_PAGE_SIZE);
    assert(first_leaf != 0 && second_leaf != 0);
    assert((*first_leaf & NUS_X86_64_PTE_PRESENT) != 0u);
    assert((*second_leaf & NUS_X86_64_PTE_PRESENT) != 0u);
    assert((*first_leaf & NUS_X86_64_PTE_ADDRESS_MASK) == frames[0]);
    assert((*second_leaf & NUS_X86_64_PTE_ADDRESS_MASK) == frames[1]);
    assert((*first_leaf & (NUS_X86_64_PTE_WRITABLE |
                           NUS_X86_64_PTE_NO_EXECUTE)) ==
           (NUS_X86_64_PTE_WRITABLE | NUS_X86_64_PTE_NO_EXECUTE));
    assert((*first_leaf & (NUS_X86_64_PTE_USER |
                           NUS_X86_64_PTE_PWT |
                           NUS_X86_64_PTE_PCD)) == 0u);
    assert(guard_below_leaf == 0 || (*guard_below_leaf & NUS_X86_64_PTE_PRESENT) == 0u);
    assert(guard_above_leaf == 0 || (*guard_above_leaf & NUS_X86_64_PTE_PRESENT) == 0u);

    /* An active stack cannot be mapped a second time. */
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, valid_base, 2u) == NUS_X86_64_KERNEL_STACK_BUSY);

    /* Unmap must remove PTEs, reclaim intermediate tables, and return PMM frames. */
    assert(nus_x86_64_kernel_stack_pmm_unmap(&stack) ==
           NUS_X86_64_KERNEL_STACK_OK);
    assert(stack.active == 0u && stack.page_count == 0u);
    assert(nusantara_os_pmm_free_frames(&pmm) == 4u);
    assert(fake.releases == 6u);
    assert(fake.invalidations == 12u);
    assert(lookup_leaf(&fake, valid_base) == 0);
    assert(lookup_leaf(&fake, valid_base + NUS_X86_64_PT_PAGE_SIZE) == 0);
    assert(lookup_leaf(&fake, valid_base - NUS_X86_64_PT_PAGE_SIZE) == 0);
    assert(lookup_leaf(&fake, valid_base + 2u * NUS_X86_64_PT_PAGE_SIZE) == 0);

    puts("Native kernel-stack PMM mapping, PTE policy, guard pages, and cleanup: PASS");
    return 0;
}
