/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/kernel-stack-pmm.h"

#include <assert.h>
#include <stdio.h>

static int dummy_table_pointer(void *context, uint64_t physical,
                               uint64_t **entries)
{
    (void)context; (void)physical; (void)entries;
    return -1;
}
static int dummy_allocate_table(void *context, uint64_t *physical,
                                uint64_t **entries)
{
    (void)context; (void)physical; (void)entries;
    return -1;
}
static int dummy_release_table(void *context, uint64_t physical)
{
    (void)context; (void)physical;
    return -1;
}
static int dummy_invalidate_sync(void *context, uint64_t address)
{
    (void)context; (void)address;
    return 0;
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
    uint64_t frames[4] = {0};
    uint8_t mapped[4] = {0};
    const uint64_t valid_base = UINT64_C(0xFFFF800000001000);

    assert(nusantara_os_pmm_init(&pmm, &extent, 1u, bitmap,
                                  sizeof(bitmap)) == NUSANTARA_OS_PMM_OK);
    ops.table_pointer = dummy_table_pointer;
    ops.allocate_table = dummy_allocate_table;
    ops.release_table = dummy_release_table;
    ops.invalidate_page_sync = dummy_invalidate_sync;

    assert(nus_x86_64_kernel_stack_pmm_init(
        &stack, &pmm, &ops, UINT64_C(0x1000), 48u,
        frames, mapped, 4u) == NUS_X86_64_KERNEL_STACK_OK);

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
    assert(nus_x86_64_kernel_stack_pmm_map(
        &stack, valid_base, 5u) ==
        NUS_X86_64_KERNEL_STACK_CAPACITY);
    assert(nusantara_os_pmm_free_frames(&pmm) == 4u);
    assert(nus_x86_64_kernel_stack_pmm_unmap(&stack) ==
        NUS_X86_64_KERNEL_STACK_OK);

    puts("Native kernel-stack PMM range contract: PASS");
    return 0;
}
