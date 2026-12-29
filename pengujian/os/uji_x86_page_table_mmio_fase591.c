#include "../../src/runtime/os/arch/x86_64/x86-page-table.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_TABLES 16u
typedef struct fake_memory {
    uint64_t physical[TEST_TABLES];
    uint64_t entries[TEST_TABLES][NUS_X86_64_PT_ENTRIES];
    unsigned int used;
    unsigned int allocations;
    unsigned int releases;
    unsigned int release_attempts;
    unsigned int invalidations;
    unsigned int sync_invalidations;
    unsigned int sync_attempts;
    int fail_sync_at;
    int fail_allocate_at;
    int fail_release;
    int fail_release_at;
    int null_entries_at;
    unsigned int release_failures;
    uint64_t last_invalidated;
    unsigned int guard_depth;
    unsigned int guard_acquires;
    unsigned int guard_releases;
    unsigned int unlocked_backend_calls;
} fake_memory;

static int find_table(fake_memory *m, uint64_t physical, uint64_t **entries) {
    unsigned int i;
    for (i = 0u; i < m->used; ++i) {
        if (m->physical[i] == physical) {
            *entries = m->entries[i];
            return 0;
        }
    }
    return -1;
}
static int table_pointer(void *context, uint64_t physical, uint64_t **entries) {
    fake_memory *m = (fake_memory *)context;
    if (m->guard_depth != 1u) ++m->unlocked_backend_calls;
    return find_table((fake_memory *)context, physical, entries);
}
static int allocate_table(void *context, uint64_t *physical, uint64_t **entries) {
    fake_memory *m = (fake_memory *)context;
    unsigned int slot = m->used;
    if (m->guard_depth != 1u) ++m->unlocked_backend_calls;
    ++m->allocations;
    if ((int)m->allocations == m->fail_allocate_at || slot >= TEST_TABLES)
        return -1;
    m->physical[slot] = UINT64_C(0x100000) +
        (uint64_t)slot * NUS_X86_64_PT_PAGE_SIZE;
    memset(m->entries[slot], 0, sizeof(m->entries[slot]));
    *physical = m->physical[slot];
    *entries = ((int)m->allocations == m->null_entries_at)
        ? 0 : m->entries[slot];
    ++m->used;
    return 0;
}
static int release_table(void *context, uint64_t physical) {
    fake_memory *m = (fake_memory *)context;
    unsigned int i;
    if (m->guard_depth != 1u) ++m->unlocked_backend_calls;
    ++m->release_attempts;
    if (m->fail_release != 0 ||
        (m->fail_release_at > 0 &&
         (int)m->release_attempts == m->fail_release_at)) {
        ++m->release_failures;
        return -1;
    }
    for (i = 0u; i < m->used; ++i) {
        if (m->physical[i] == physical) {
            ++m->releases;
            m->physical[i] = 0u;
            return 0;
        }
    }
    return -1;
}
static void invalidate_page(void *context, uint64_t virtual_address) {
    fake_memory *m = (fake_memory *)context;
    if (m->guard_depth != 1u) ++m->unlocked_backend_calls;
    ++m->invalidations;
    m->last_invalidated = virtual_address;
}
static int invalidate_page_sync(void *context, uint64_t virtual_address) {
    fake_memory *m = (fake_memory *)context;
    if (m->guard_depth != 1u) ++m->unlocked_backend_calls;
    ++m->sync_attempts;
    ++m->sync_invalidations;
    m->last_invalidated = virtual_address;
    return (m->fail_sync_at > 0 &&
            (int)m->sync_attempts == m->fail_sync_at) ? -1 : 0;
}
static int acquire_guard(void *context) {
    fake_memory *m = (fake_memory *)context;
    if (m->guard_depth != 0u) return -1;
    m->guard_depth = 1u;
    ++m->guard_acquires;
    return 0;
}
static void release_guard(void *context) {
    fake_memory *m = (fake_memory *)context;
    assert(m->guard_depth == 1u);
    m->guard_depth = 0u;
    ++m->guard_releases;
}
static nus_x86_64_page_table_ops make_ops(fake_memory *m) {
    nus_x86_64_page_table_ops ops = {
        m, table_pointer, allocate_table, release_table, invalidate_page,
        acquire_guard, release_guard, 0
    };
    return ops;
}
static void init_memory(fake_memory *m) {
    memset(m, 0, sizeof(*m));
    m->used = 1u;
    m->physical[0] = UINT64_C(0x100000);
    m->fail_allocate_at = -1;
    m->fail_release_at = -1;
    m->null_entries_at = -1;
}

int main(void) {
    fake_memory m;
    nus_x86_64_page_table_ops ops;
    uint64_t *root;
    uint64_t va = UINT64_C(0xFFFF800000400000);
    uint64_t pa = UINT64_C(0xFEBF0000);
    uint64_t leaf;

    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(m.allocations == 3u && m.invalidations == 1u);
    assert(m.last_invalidated == va);

    leaf = root[(va >> 39) & 0x1FFu];
    assert((leaf & NUS_X86_64_PTE_USER) == 0u);
    {
        uint64_t *pdpt, *pd, *pt;
        assert(find_table(&m, leaf & NUS_X86_64_PTE_ADDRESS_MASK, &pdpt) == 0);
        leaf = pdpt[(va >> 30) & 0x1FFu];
        assert(find_table(&m, leaf & NUS_X86_64_PTE_ADDRESS_MASK, &pd) == 0);
        leaf = pd[(va >> 21) & 0x1FFu];
        assert(find_table(&m, leaf & NUS_X86_64_PTE_ADDRESS_MASK, &pt) == 0);
        leaf = pt[(va >> 12) & 0x1FFu];
        assert((leaf & NUS_X86_64_PTE_PRESENT) != 0u);
        assert((leaf & NUS_X86_64_PTE_WRITABLE) != 0u);
        assert((leaf & NUS_X86_64_PTE_USER) == 0u);
        assert((leaf & NUS_X86_64_PTE_NO_EXECUTE) != 0u);
        assert((leaf & (NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_PWT)) ==
            (NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_PWT));
        assert((leaf & NUS_X86_64_PTE_ADDRESS_MASK) == pa);
    }
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_ALREADY_MAPPED);
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa + 0x1000u, 36u) == NUS_X86_64_PT_CONFLICT);
    {
        uint64_t root_entry = root[(va >> 39) & 0x1FFu];
        root[(va >> 39) & 0x1FFu] &= ~NUS_X86_64_PTE_WRITABLE;
        assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
            va, pa, 36u) == NUS_X86_64_PT_CONFLICT);
        root[(va >> 39) & 0x1FFu] = root_entry;
    }
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(m.invalidations >= 5u);
    assert(m.releases == 3u);
    assert(root[(va >> 39) & 0x1FFu] == 0u);
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_NOT_MAPPED);

    /* A sibling mapping must keep the shared intermediate tables alive. */
    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va + 0x1000u, pa + 0x1000u, 36u) == NUS_X86_64_PT_OK);
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(m.releases == 0u);
    assert((root[(va >> 39) & 0x1FFu] & NUS_X86_64_PTE_PRESENT) != 0u);
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va + 0x1000u, pa + 0x1000u, 36u) == NUS_X86_64_PT_OK);
    assert(m.releases == 3u);
    assert(root[(va >> 39) & 0x1FFu] == 0u);

    /* Failed release leaves the empty child table reachable for retry. */
    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    m.fail_release = 1;
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_CLEANUP_FAILURE);
    assert((root[(va >> 39) & 0x1FFu] & NUS_X86_64_PTE_PRESENT) != 0u);
    m.fail_release = 0;
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(m.releases == 3u);

    /* Every pruning depth must be retryable: PT, PD, and PDPT release. */
    {
        int fail_at;
        for (fail_at = 1; fail_at <= 3; ++fail_at) {
            init_memory(&m); ops = make_ops(&m);
            assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
            assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
                va, pa, 36u) == NUS_X86_64_PT_OK);
            m.fail_release_at = fail_at;
            assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
                va, pa, 36u) == NUS_X86_64_PT_CLEANUP_FAILURE);
            m.fail_release_at = -1;
            assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
                va, pa, 36u) == NUS_X86_64_PT_OK);
            assert(m.releases == 3u);
            assert(root[(va >> 39) & 0x1FFu] == 0u);
        }
    }

    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    m.used = 2u;
    m.physical[1] = UINT64_C(0x101000);
    root[(va >> 39) & 0x1FFu] =
        UINT64_C(0x101000) | NUS_X86_64_PTE_PRESENT;
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_CONFLICT);
    assert(m.allocations == 0u);
    assert((root[(va >> 39) & 0x1FFu] & NUS_X86_64_PTE_PRESENT) != 0u);

    init_memory(&m); ops = make_ops(&m);
    m.fail_allocate_at = 2;
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_BACKEND_FAILURE);
    assert(m.releases == 1u);
    /* Rollback detaches the newly linked table and invalidates its VA before
     * the frame can be returned to the allocator. */
    assert(m.invalidations == 1u);

    /* A failed frame release must be reported, while its parent entry is
     * still detached so no live page table references the leaked frame. */
    init_memory(&m); ops = make_ops(&m);
    m.fail_allocate_at = 2;
    m.fail_release = 1;
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_CLEANUP_FAILURE);
    assert(m.release_failures == 1u);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    assert(root[(va >> 39) & 0x1FFu] == 0u);
    /* The detached-but-not-released frame still requires invalidation. */
    assert(m.invalidations == 1u);

    /* A successful allocation with an unusable table pointer must also
     * report a failed release instead of silently leaking its frame. */
    init_memory(&m); ops = make_ops(&m);
    m.null_entries_at = 1;
    m.fail_release = 1;
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_CLEANUP_FAILURE);
    assert(m.release_failures == 1u);
    assert(m.invalidations == 0u);

    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0001000000000000), pa, 36u) ==
        NUS_X86_64_PT_NON_CANONICAL);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va + 1u, pa, 36u) == NUS_X86_64_PT_INVALID_ARGUMENT);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, UINT64_C(0x1000000000), 36u) ==
        NUS_X86_64_PT_INVALID_ARGUMENT);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, 0u, 36u) == NUS_X86_64_PT_INVALID_ARGUMENT);

    assert(m.guard_depth == 0u);
    assert(m.guard_acquires == m.guard_releases);
    assert(m.unlocked_backend_calls == 0u);

    /* A failed leaf shootdown restores the mapping and retains every table. */
    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    ops.invalidate_page_sync = invalidate_page_sync;
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    m.fail_sync_at = (int)m.sync_attempts + 1;
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_TLB_FAILURE);
    assert(m.releases == 0u);
    {
        uint64_t root_entry = root[(va >> 39) & 0x1FFu];
        uint64_t *pdpt, *pd, *pt;
        assert((root_entry & NUS_X86_64_PTE_PRESENT) != 0u);
        assert(find_table(&m, root_entry & NUS_X86_64_PTE_ADDRESS_MASK, &pdpt) == 0);
        assert(find_table(&m, pdpt[(va >> 30) & 0x1FFu] &
            NUS_X86_64_PTE_ADDRESS_MASK, &pd) == 0);
        assert(find_table(&m, pd[(va >> 21) & 0x1FFu] &
            NUS_X86_64_PTE_ADDRESS_MASK, &pt) == 0);
        assert((pt[(va >> 12) & 0x1FFu] & NUS_X86_64_PTE_PRESENT) != 0u);
    }
    m.fail_sync_at = -1;
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(m.releases == 3u);

    /* If a parent unlink shootdown fails after the leaf was cleared, restore
     * the parent and retain its frame; a later retry can prune safely. */
    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    ops.invalidate_page_sync = invalidate_page_sync;
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    m.fail_sync_at = (int)m.sync_attempts + 2;
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_TLB_FAILURE);
    assert(m.releases == 0u);
    assert((root[(va >> 39) & 0x1FFu] & NUS_X86_64_PTE_PRESENT) != 0u);
    m.fail_sync_at = -1;
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(m.releases == 3u);

    assert(m.guard_depth == 0u);
    assert(m.guard_acquires == m.guard_releases);
    assert(m.unlocked_backend_calls == 0u);


    /* Kernel stack PTEs are normal cached RAM, supervisor-only, RW and NX. */
    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    assert(nus_x86_64_pt_map_kernel_stack_page(&ops, UINT64_C(0x100000),
        va, UINT64_C(0x200000), 36u) == NUS_X86_64_PT_OK);
    {
        uint64_t *pdpt, *pd, *pt;
        uint64_t pml4e = root[(va >> 39) & 0x1FFu];
        assert(find_table(&m, pml4e & NUS_X86_64_PTE_ADDRESS_MASK, &pdpt) == 0);
        assert((pml4e & NUS_X86_64_PTE_USER) == 0u);
        assert(find_table(&m, pdpt[(va >> 30) & 0x1FFu] &
            NUS_X86_64_PTE_ADDRESS_MASK, &pd) == 0);
        assert(find_table(&m, pd[(va >> 21) & 0x1FFu] &
            NUS_X86_64_PTE_ADDRESS_MASK, &pt) == 0);
        leaf = pt[(va >> 12) & 0x1FFu];
        assert((leaf & NUS_X86_64_PTE_PRESENT) != 0u);
        assert((leaf & NUS_X86_64_PTE_WRITABLE) != 0u);
        assert((leaf & NUS_X86_64_PTE_USER) == 0u);
        assert((leaf & NUS_X86_64_PTE_NO_EXECUTE) != 0u);
        assert((leaf & (NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_PWT)) == 0u);
        assert((leaf & NUS_X86_64_PTE_ADDRESS_MASK) == UINT64_C(0x200000));
        /* Adjacent virtual pages remain absent: guard pages are not mapped. */
        assert((pt[((va - 0x1000u) >> 12) & 0x1FFu] &
            NUS_X86_64_PTE_PRESENT) == 0u);
        assert((pt[((va + 0x1000u) >> 12) & 0x1FFu] &
            NUS_X86_64_PTE_PRESENT) == 0u);
    }
    assert(nus_x86_64_pt_unmap_kernel_stack_page(&ops, UINT64_C(0x100000),
        va, UINT64_C(0x200000), 36u) == NUS_X86_64_PT_OK);
    assert(nus_x86_64_pt_unmap_kernel_stack_page(&ops, UINT64_C(0x100000),
        va, UINT64_C(0x200000), 36u) == NUS_X86_64_PT_NOT_MAPPED);

    /* Do not unmap a PTE owned by another mapping policy. */
    init_memory(&m); ops = make_ops(&m);
    assert(nus_x86_64_pt_map_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);
    assert(nus_x86_64_pt_unmap_kernel_stack_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_CONFLICT);
    assert(nus_x86_64_pt_unmap_mmio_page(&ops, UINT64_C(0x100000),
        va, pa, 36u) == NUS_X86_64_PT_OK);

    /* Failed synchronous shootdown must restore and retain the stack PTE. */
    init_memory(&m); ops = make_ops(&m);
    ops.invalidate_page_sync = invalidate_page_sync;
    assert(nus_x86_64_pt_map_kernel_stack_page(&ops, UINT64_C(0x100000),
        va, UINT64_C(0x200000), 36u) == NUS_X86_64_PT_OK);
    m.fail_sync_at = (int)m.sync_attempts + 1;
    assert(nus_x86_64_pt_unmap_kernel_stack_page(&ops, UINT64_C(0x100000),
        va, UINT64_C(0x200000), 36u) == NUS_X86_64_PT_TLB_FAILURE);
    assert(m.releases == 0u);
    m.fail_sync_at = -1;
    assert(nus_x86_64_pt_unmap_kernel_stack_page(&ops, UINT64_C(0x100000),
        va, UINT64_C(0x200000), 36u) == NUS_X86_64_PT_OK);

    /* User mappings require USER at every walk level, enforce W^X, and
     * preserve supervisor-only branches rather than widening them. */
    init_memory(&m); ops = make_ops(&m);
    assert(find_table(&m, UINT64_C(0x100000), &root) == 0);
    assert(nus_x86_64_pt_map_user_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040000000), UINT64_C(0x300000), 36u, 0u, 1u)
        == NUS_X86_64_PT_OK);
    {
        uint64_t *pdpt, *pd, *pt;
        uint64_t e = root[(UINT64_C(0x0000000040000000) >> 39) & 0x1FFu];
        assert((e & NUS_X86_64_PTE_USER) != 0u);
        assert(find_table(&m, e & NUS_X86_64_PTE_ADDRESS_MASK, &pdpt) == 0);
        e = pdpt[(UINT64_C(0x0000000040000000) >> 30) & 0x1FFu];
        assert((e & NUS_X86_64_PTE_USER) != 0u);
        assert(find_table(&m, e & NUS_X86_64_PTE_ADDRESS_MASK, &pd) == 0);
        e = pd[(UINT64_C(0x0000000040000000) >> 21) & 0x1FFu];
        assert((e & NUS_X86_64_PTE_USER) != 0u);
        assert(find_table(&m, e & NUS_X86_64_PTE_ADDRESS_MASK, &pt) == 0);
        leaf = pt[(UINT64_C(0x0000000040000000) >> 12) & 0x1FFu];
        assert((leaf & NUS_X86_64_PTE_USER) != 0u);
        assert((leaf & NUS_X86_64_PTE_WRITABLE) == 0u);
        assert((leaf & NUS_X86_64_PTE_NO_EXECUTE) == 0u);
        assert((leaf & NUS_X86_64_PTE_ADDRESS_MASK) == UINT64_C(0x300000));
    }
    assert(nus_x86_64_pt_unmap_user_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040000000), UINT64_C(0x300000), 36u, 0u, 1u)
        == NUS_X86_64_PT_OK);
    assert(nus_x86_64_pt_map_user_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040000000), UINT64_C(0x301000), 36u, 1u, 0u)
        == NUS_X86_64_PT_OK);
    assert(nus_x86_64_pt_map_user_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040001000), UINT64_C(0x302000), 36u, 1u, 1u)
        == NUS_X86_64_PT_INVALID_ARGUMENT);
    assert(nus_x86_64_pt_unmap_user_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040000000), UINT64_C(0x301000), 36u, 1u, 0u)
        == NUS_X86_64_PT_OK);

    /* A user mapping cannot promote an existing supervisor-only hierarchy. */
    init_memory(&m); ops = make_ops(&m);
    assert(nus_x86_64_pt_map_kernel_stack_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040000000), UINT64_C(0x200000), 36u)
        == NUS_X86_64_PT_OK);
    assert(nus_x86_64_pt_map_user_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040001000), UINT64_C(0x301000), 36u, 1u, 0u)
        == NUS_X86_64_PT_CONFLICT);
    assert(nus_x86_64_pt_unmap_kernel_stack_page(&ops, UINT64_C(0x100000),
        UINT64_C(0x0000000040000000), UINT64_C(0x200000), 36u)
        == NUS_X86_64_PT_OK);

    puts("[LULUS] Phase 591/603/606 + native kernel-stack PTE page-table mapping, guard, and synchronous TLB reclaim");
    return 0;
}
