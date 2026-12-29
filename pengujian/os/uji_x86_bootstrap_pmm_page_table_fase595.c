#include "x86-64-virtual-layout.h"
/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-bootstrap-pmm-page-table.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static _Alignas(4096) uint64_t table_entries[NUS_X86_64_PT_ENTRIES];
static uint64_t allocated_frame = UINT64_C(0x00300000);
static int frame_allocated;
static int fail_release_once = 1;
static int fail_resolve_once = 1;
static unsigned int invalidations;

static uint64_t fake_allocate(void)
{
    if (frame_allocated) return 0u;
    frame_allocated = 1;
    return allocated_frame;
}

static uint64_t fake_release(uint64_t frame)
{
    if (frame != allocated_frame || !frame_allocated) return 0u;
    if (fail_release_once) {
        fail_release_once = 0;
        return 0u;
    }
    frame_allocated = 0;
    return 1u;
}

static int fake_resolve(void *context, uint64_t physical, uint64_t **entries)
{
    (void)context;
    if (physical != allocated_frame || entries == 0) return -1;
    if (fail_resolve_once) {
        fail_resolve_once = 0;
        return -1;
    }
    *entries = table_entries;
    return 0;
}

static void fake_invalidate(void *context, uint64_t address)
{
    (void)context;
    (void)address;
    ++invalidations;
}

int main(void)
{
    nus_x86_64_bootstrap_pmm_page_table backend = {0};
    nus_x86_64_page_table_ops ops = {0};
    uint64_t physical = 99u;
    uint64_t *entries = (uint64_t *)(uintptr_t)1u;

    memset(table_entries, 0xA5, sizeof(table_entries));
    assert(nus_x86_64_bootstrap_pmm_page_table_init(
        &backend, fake_allocate, fake_release, fake_resolve, 0,
        fake_invalidate, 0, &ops) == 0);
    assert(ops.invalidate_page_sync != 0);

    /* Resolve fails and the first rollback also fails: retain ownership. */
    assert(ops.allocate_table(ops.context, &physical, &entries) != 0);
    assert(physical == 0u && entries == 0);
    assert(backend.pending_release_frame == allocated_frame);
    assert(frame_allocated == 1);

    /* Never lose the pending frame by reinitializing the backend. */
    assert(nus_x86_64_bootstrap_pmm_page_table_init(
        &backend, fake_allocate, fake_release, fake_resolve, 0,
        fake_invalidate, 0, &ops) != 0);
    assert(backend.pending_release_frame == allocated_frame);

    /* Retry release before allocating again, then return a clean table. */
    assert(ops.allocate_table(ops.context, &physical, &entries) == 0);
    assert(physical == allocated_frame);
    assert(entries == table_entries);
    assert(backend.pending_release_frame == 0u);
    assert(frame_allocated == 1);
    assert(table_entries[0] == 0u && table_entries[511] == 0u);

    assert(ops.release_table(ops.context, physical) == 0);
    assert(frame_allocated == 0);

    /* The synchronous contract is implemented for the single active BSP. */
    assert(ops.invalidate_page_sync(
        ops.context, NUS_X86_64_VA_PCI_MMIO_BASE) == 0);
    assert(invalidations == 1u);
    puts("Phase 595: bootstrap PMM rollback and BSP sync invalidation: PASS");
    return 0;
}
