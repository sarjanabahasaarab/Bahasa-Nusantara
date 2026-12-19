/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-page-table-pmm.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct resolver_context {
    nusantara_os_physical_frame_allocator_t *pmm;
    uint64_t expected_frame;
    int fail_once;
} resolver_context;

static _Alignas(4096) uint64_t table_entries[NUS_X86_64_PT_ENTRIES];

static int resolve_table(void *opaque, uint64_t physical, uint64_t **entries)
{
    resolver_context *context = (resolver_context *)opaque;
    if (context == 0 || entries == 0 || physical == 0u) return -1;
    if (context->fail_once) {
        context->fail_once = 0;
        /* Inject a transient PMM failure after allocation but before rollback. */
        context->pmm->initialized = 0u;
        return -1;
    }
    *entries = table_entries;
    return 0;
}

static void invalidate_page(void *context, uint64_t address)
{
    (void)context;
    (void)address;
}

int main(void)
{
    const nusantara_os_memory_extent_t extent = {
        UINT64_C(0x100000), UINT64_C(0x4000)
    };
    uint8_t state_map[1] = {0u};
    nusantara_os_physical_frame_allocator_t pmm = {0};
    nus_x86_64_page_table_pmm backend = {0};
    nus_x86_64_page_table_ops ops = {0};
    resolver_context resolver = {&pmm, 0u, 1};
    uint64_t physical = 0u;
    uint64_t *entries = 0;

    assert(nusantara_os_pmm_init(&pmm, &extent, 1u, state_map,
           sizeof(state_map)) == NUSANTARA_OS_PMM_OK);
    assert(nus_x86_64_page_table_pmm_init(&backend, &pmm, resolve_table,
           &resolver, invalidate_page, 0, &ops) == 0);

    assert(ops.allocate_table(ops.context, &physical, &entries) != 0);
    assert(physical == 0u && entries == 0);
    assert(backend.pending_release_frame == extent.base);
    assert(pmm.free_frames == 3u);

    /* Reinitialization must not discard a frame awaiting PMM release. */
    assert(nus_x86_64_page_table_pmm_init(&backend, &pmm, resolve_table,
           &resolver, invalidate_page, 0, &ops) != 0);
    assert(backend.pending_release_frame == extent.base);

    /* The next allocation must first retry and complete the retained rollback. */
    pmm.initialized = 1u;
    assert(ops.allocate_table(ops.context, &physical, &entries) == 0);
    assert(physical == extent.base);
    assert(entries == table_entries);
    assert(backend.pending_release_frame == 0u);
    assert(pmm.free_frames == 3u);

    assert(ops.release_table(ops.context, physical) == 0);
    assert(pmm.free_frames == 4u);
    puts("Phase 593: PMM page-table frame rollback retry: PASS");
    return 0;
}
