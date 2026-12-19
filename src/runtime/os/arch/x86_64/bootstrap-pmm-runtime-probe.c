/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-bootstrap-direct-map.h"
#include <stdint.h>

#ifndef NUS_X86_BOOTSTRAP_PMM_ALLOCATE_ADDRESS
#error "Native bootstrap PMM allocate entry address is required"
#endif
#ifndef NUS_X86_BOOTSTRAP_PMM_RELEASE_ADDRESS
#error "Native bootstrap PMM release entry address is required"
#endif

static void invalidate_local_page(void *context, uint64_t virtual_address)
{
    (void)context;
    __asm__ volatile ("invlpg (%0)" : : "r"((uintptr_t)virtual_address) : "memory");
}

/*
 * Runs after the bootstrap has loaded its four-level page tables and direct
 * map. It binds the actual Phase 90 System V AMD64 entrypoints to the Phase
 * 595 adapter, then allocates, resolves, zeroes and releases one real frame.
 * This is BSP-only; it deliberately does not install new mappings.
 */
int nusantara_kernel_native_bootstrap_pmm_probe(void)
{
    nus_x86_64_bootstrap_direct_map direct_map = { 0u, 0u };
    nus_x86_64_bootstrap_pmm_page_table backend = { 0 };
    nus_x86_64_page_table_ops ops = { 0 };
    nus_x86_64_bootstrap_pmm_allocate_fn allocate =
        (nus_x86_64_bootstrap_pmm_allocate_fn)(uintptr_t)
            NUS_X86_BOOTSTRAP_PMM_ALLOCATE_ADDRESS;
    nus_x86_64_bootstrap_pmm_release_fn release =
        (nus_x86_64_bootstrap_pmm_release_fn)(uintptr_t)
            NUS_X86_BOOTSTRAP_PMM_RELEASE_ADDRESS;
    uint64_t physical = 0u;
    uint64_t *entries = 0;

    if (nus_x86_64_bootstrap_direct_map_init(&direct_map) != 0)
        return -1;
    if (nus_x86_64_bootstrap_pmm_page_table_init(
            &backend, allocate, release,
            nus_x86_64_bootstrap_direct_map_resolve, &direct_map,
            invalidate_local_page, 0, &ops) != 0)
        return -2;
    if (ops.allocate_table(ops.context, &physical, &entries) != 0)
        return -3;
    if (physical == 0u || entries == 0 ||
        ((uintptr_t)entries & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u ||
        (uintptr_t)entries !=
            (uintptr_t)(direct_map.virtual_base + physical)) {
        if (physical != 0u)
            (void)ops.release_table(ops.context, physical);
        return -4;
    }
    /* allocate_table zeroes the resolved physical page through the live alias. */
    if (entries[0] != 0u || entries[NUS_X86_64_PT_ENTRIES - 1u] != 0u) {
        (void)ops.release_table(ops.context, physical);
        return -5;
    }
    if (ops.release_table(ops.context, physical) != 0)
        return -6;
    return 0;
}
