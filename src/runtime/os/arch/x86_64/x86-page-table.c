#include "x86-page-table.h"

typedef struct created_table {
    uint64_t *parent_entry;
    uint64_t physical;
} created_table;

static int canonical_48(uint64_t address) {
    const uint64_t upper = address >> 48;
    const uint64_t sign = (address >> 47) & 1u;
    return sign ? upper == UINT64_C(0xFFFF) : upper == 0u;
}

static int valid_ops(const nus_x86_64_page_table_ops *ops) {
    return ops != 0 && ops->table_pointer != 0 &&
           ops->allocate_table != 0 && ops->release_table != 0 &&
           (ops->invalidate_page != 0 || ops->invalidate_page_sync != 0) &&
           ((ops->acquire_mutation_guard == 0 &&
             ops->release_mutation_guard == 0) ||
            (ops->acquire_mutation_guard != 0 &&
             ops->release_mutation_guard != 0));
}

static int valid_frame(uint64_t physical, uint8_t bits) {
    if (physical == 0u || bits < 12u || bits > 52u ||
        (physical & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return 0;
    if ((physical & ~NUS_X86_64_PTE_ADDRESS_MASK) != 0u)
        return 0;
    if (bits < 52u && (physical >> bits) != 0u) return 0;
    return 1;
}

static int invalidate_page(const nus_x86_64_page_table_ops *ops,
                           uint64_t virtual_address) {
    if (ops->invalidate_page_sync != 0)
        return ops->invalidate_page_sync(ops->context, virtual_address) == 0
            ? 0 : -1;
    if (ops->invalidate_page != 0)
        ops->invalidate_page(ops->context, virtual_address);
    return 0;
}

static int rollback_tables(const nus_x86_64_page_table_ops *ops,
                           created_table *created, unsigned int count,
                           uint64_t virtual_address) {
    int cleanup_failed = 0;
    while (count != 0u) {
        created_table *item = &created[--count];
        /* Detach first: a failed release may leak a frame, but cannot leave
         * a page-table entry pointing at a frame the allocator may reuse. */
        *item->parent_entry = 0u;
        /* Do not recycle a detached table until all CPUs have discarded any
         * cached walk state for this address. A failed barrier intentionally
         * leaks/retains the frame for a later safe recovery path. */
        if (invalidate_page(ops, virtual_address) != 0) {
            cleanup_failed = 1;
            continue;
        }
        if (ops->release_table(ops->context, item->physical) != 0)
            cleanup_failed = 1;
    }
    return cleanup_failed;
}

static int descend(const nus_x86_64_page_table_ops *ops,
                   uint64_t *parent, unsigned int index,
                   uint8_t physical_bits, uint64_t parent_flags, created_table *created,
                   unsigned int *created_count, uint64_t **child) {
    uint64_t entry = parent[index];
    uint64_t physical = 0u;
    uint64_t *entries = 0;

    if ((entry & NUS_X86_64_PTE_PRESENT) == 0u) {
        if (ops->allocate_table(ops->context, &physical, &entries) != 0)
            return NUS_X86_64_PT_BACKEND_FAILURE;
        if (entries == 0 || !valid_frame(physical, physical_bits)) {
            if (physical != 0u &&
                ops->release_table(ops->context, physical) != 0)
                return NUS_X86_64_PT_CLEANUP_FAILURE;
            return NUS_X86_64_PT_BACKEND_FAILURE;
        }
        parent[index] = physical | NUS_X86_64_PTE_PRESENT |
                        NUS_X86_64_PTE_WRITABLE | parent_flags;
        created[*created_count].parent_entry = &parent[index];
        created[*created_count].physical = physical;
        ++*created_count;
        *child = entries;
        return NUS_X86_64_PT_OK;
    }

    if ((entry & NUS_X86_64_PTE_LARGE) != 0u ||
        (entry & NUS_X86_64_PTE_WRITABLE) == 0u ||
        (entry & parent_flags) != parent_flags)
        return NUS_X86_64_PT_CONFLICT;
    physical = entry & NUS_X86_64_PTE_ADDRESS_MASK;
    if (!valid_frame(physical, physical_bits) ||
        ops->table_pointer(ops->context, physical, &entries) != 0 ||
        entries == 0)
        return NUS_X86_64_PT_BACKEND_FAILURE;
    *child = entries;
    return NUS_X86_64_PT_OK;
}

static int map_page_locked(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t physical_address, uint8_t physical_address_bits,
    uint64_t leaf_flags, uint64_t parent_flags) {
    uint64_t *pml4 = 0, *pdpt = 0, *pd = 0, *pt = 0;
    uint64_t *tables[4];
    created_table created[3];
    unsigned int created_count = 0u;
    const unsigned int indexes[4] = {
        (unsigned int)((virtual_address >> 39) & 0x1FFu),
        (unsigned int)((virtual_address >> 30) & 0x1FFu),
        (unsigned int)((virtual_address >> 21) & 0x1FFu),
        (unsigned int)((virtual_address >> 12) & 0x1FFu)
    };
    int status;

    if (!valid_ops(ops) ||
        !valid_frame(pml4_physical, physical_address_bits) ||
        !valid_frame(physical_address, physical_address_bits) ||
        (virtual_address & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return NUS_X86_64_PT_INVALID_ARGUMENT;
    if (!canonical_48(virtual_address)) return NUS_X86_64_PT_NON_CANONICAL;
    if (ops->table_pointer(ops->context, pml4_physical, &pml4) != 0 ||
        pml4 == 0) return NUS_X86_64_PT_BACKEND_FAILURE;

    tables[0] = pml4;
    status = descend(ops, tables[0], indexes[0], physical_address_bits,
                     parent_flags, created, &created_count, &pdpt);
    if (status != NUS_X86_64_PT_OK) goto fail;
    tables[1] = pdpt;
    status = descend(ops, tables[1], indexes[1], physical_address_bits,
                     parent_flags, created, &created_count, &pd);
    if (status != NUS_X86_64_PT_OK) goto fail;
    tables[2] = pd;
    status = descend(ops, tables[2], indexes[2], physical_address_bits,
                     parent_flags, created, &created_count, &pt);
    if (status != NUS_X86_64_PT_OK) goto fail;

    if ((pt[indexes[3]] & NUS_X86_64_PTE_PRESENT) != 0u) {
        status = NUS_X86_64_PT_ALREADY_MAPPED;
        goto fail;
    }

    pt[indexes[3]] = physical_address | NUS_X86_64_PTE_PRESENT | leaf_flags;
    if (invalidate_page(ops, virtual_address) != 0) {
        pt[indexes[3]] = 0u;
        (void)invalidate_page(ops, virtual_address);
        status = NUS_X86_64_PT_TLB_FAILURE;
        goto fail;
    }
    return NUS_X86_64_PT_OK;

fail:
    if (rollback_tables(ops, created, created_count, virtual_address) != 0)
        return NUS_X86_64_PT_CLEANUP_FAILURE;
    return status;
}

static int unmap_page_locked(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t expected_physical_address, uint8_t physical_address_bits,
    uint64_t expected_leaf_flags) {
    uint64_t *tables[4] = { 0, 0, 0, 0 };
    uint64_t child_physical[4] = { 0u, 0u, 0u, 0u };
    uint64_t entry;
    const unsigned int indexes[4] = {
        (unsigned int)((virtual_address >> 39) & 0x1FFu),
        (unsigned int)((virtual_address >> 30) & 0x1FFu),
        (unsigned int)((virtual_address >> 21) & 0x1FFu),
        (unsigned int)((virtual_address >> 12) & 0x1FFu)
    };
    unsigned int level;
    unsigned int prune_from = 3u;
    int leaf_was_present = 0;
    int pruned_table = 0;

    if (!valid_ops(ops) ||
        !valid_frame(pml4_physical, physical_address_bits) ||
        !valid_frame(expected_physical_address, physical_address_bits) ||
        (virtual_address & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return NUS_X86_64_PT_INVALID_ARGUMENT;
    if (!canonical_48(virtual_address)) return NUS_X86_64_PT_NON_CANONICAL;
    if (ops->table_pointer(ops->context, pml4_physical, &tables[0]) != 0 ||
        tables[0] == 0) return NUS_X86_64_PT_BACKEND_FAILURE;

    /* A missing child can mean an earlier retry already pruned that level.
     * Keep the highest still-reachable table and continue pruning upward. */
    for (level = 0u; level < 3u; ++level) {
        entry = tables[level][indexes[level]];
        if ((entry & NUS_X86_64_PTE_PRESENT) == 0u) {
            prune_from = level;
            break;
        }
        if ((entry & NUS_X86_64_PTE_LARGE) != 0u ||
            (entry & NUS_X86_64_PTE_WRITABLE) == 0u)
            return NUS_X86_64_PT_CONFLICT;
        child_physical[level + 1u] =
            entry & NUS_X86_64_PTE_ADDRESS_MASK;
        if (!valid_frame(child_physical[level + 1u], physical_address_bits) ||
            ops->table_pointer(ops->context, child_physical[level + 1u],
                               &tables[level + 1u]) != 0 ||
            tables[level + 1u] == 0)
            return NUS_X86_64_PT_BACKEND_FAILURE;
    }

    if (prune_from == 3u) {
        entry = tables[3][indexes[3]];
        leaf_was_present = (entry & NUS_X86_64_PTE_PRESENT) != 0u;
        if (leaf_was_present) {
            if ((entry & NUS_X86_64_PTE_ADDRESS_MASK) != expected_physical_address)
                return NUS_X86_64_PT_CONFLICT;
            if ((entry & (NUS_X86_64_PTE_USER | NUS_X86_64_PTE_WRITABLE |
                          NUS_X86_64_PTE_NO_EXECUTE | NUS_X86_64_PTE_PCD |
                          NUS_X86_64_PTE_PWT)) != expected_leaf_flags)
                return NUS_X86_64_PT_CONFLICT;
            tables[3][indexes[3]] = 0u;
            if (invalidate_page(ops, virtual_address) != 0) {
                /* Keep the old mapping intact if any CPU may still hold it. */
                tables[3][indexes[3]] = entry;
                (void)invalidate_page(ops, virtual_address);
                return NUS_X86_64_PT_TLB_FAILURE;
            }
        }
    } else if (prune_from == 0u) {
        return NUS_X86_64_PT_NOT_MAPPED;
    }

    /* Only reclaim completely empty tables. The parent link is restored if
     * release fails, so the still-owned frame remains reachable for retry.
     * Caller must serialize mutations for this address space. */
    for (level = prune_from; level != 0u; --level) {
        unsigned int index;
        int empty = 1;
        uint64_t *candidate = tables[level];
        uint64_t *parent = tables[level - 1u];
        uint64_t parent_entry = parent[indexes[level - 1u]];

        if (candidate == 0 || child_physical[level] == 0u)
            return NUS_X86_64_PT_BACKEND_FAILURE;
        for (index = 0u; index < NUS_X86_64_PT_ENTRIES; ++index) {
            if ((candidate[index] & NUS_X86_64_PTE_PRESENT) != 0u) {
                empty = 0;
                break;
            }
        }
        if (!empty) break;

        parent[indexes[level - 1u]] = 0u;
        if (invalidate_page(ops, virtual_address) != 0) {
            /* The detached frame remains allocated and is made reachable
             * again before returning; a failed barrier never frees it. */
            parent[indexes[level - 1u]] = parent_entry;
            (void)invalidate_page(ops, virtual_address);
            return NUS_X86_64_PT_TLB_FAILURE;
        }
        if (ops->release_table(ops->context, child_physical[level]) != 0) {
            parent[indexes[level - 1u]] = parent_entry;
            (void)invalidate_page(ops, virtual_address);
            return NUS_X86_64_PT_CLEANUP_FAILURE;
        }
        pruned_table = 1;
    }
    if (!leaf_was_present && !pruned_table)
        return NUS_X86_64_PT_NOT_MAPPED;
    return NUS_X86_64_PT_OK;
}

/* Phase 603: guard the complete page-table transaction, not individual
 * writes. This keeps allocation rollback, pruning, and invalidation inside
 * one critical section. Legacy callers may omit both callbacks and must
 * provide external serialization. */
static int acquire_guard(const nus_x86_64_page_table_ops *ops)
{
    if (ops == 0) return NUS_X86_64_PT_INVALID_ARGUMENT;
    if (ops->acquire_mutation_guard == 0 &&
        ops->release_mutation_guard == 0)
        return NUS_X86_64_PT_OK;
    if (ops->acquire_mutation_guard == 0 ||
        ops->release_mutation_guard == 0)
        return NUS_X86_64_PT_INVALID_ARGUMENT;
    return ops->acquire_mutation_guard(ops->context) == 0
        ? NUS_X86_64_PT_OK : NUS_X86_64_PT_BACKEND_FAILURE;
}

static void release_guard(const nus_x86_64_page_table_ops *ops)
{
    if (ops != 0 && ops->release_mutation_guard != 0)
        ops->release_mutation_guard(ops->context);
}

int nus_x86_64_pt_map_mmio_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t physical_address, uint8_t physical_address_bits)
{
    int status = acquire_guard(ops);
    if (status != NUS_X86_64_PT_OK) return status;
    status = map_page_locked(ops, pml4_physical, virtual_address,
        physical_address, physical_address_bits,
        NUS_X86_64_PTE_WRITABLE | NUS_X86_64_PTE_PWT |
        NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_NO_EXECUTE, 0u);
    release_guard(ops);
    return status;
}

int nus_x86_64_pt_unmap_mmio_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t expected_physical_address, uint8_t physical_address_bits)
{
    int status = acquire_guard(ops);
    if (status != NUS_X86_64_PT_OK) return status;
    status = unmap_page_locked(ops, pml4_physical, virtual_address,
        expected_physical_address, physical_address_bits,
        NUS_X86_64_PTE_WRITABLE | NUS_X86_64_PTE_PWT |
        NUS_X86_64_PTE_PCD | NUS_X86_64_PTE_NO_EXECUTE);
    release_guard(ops);
    return status;
}

/* Kernel stacks are normal cacheable RAM: supervisor-only, writable, NX.
 * Unlike the MMIO path, PWT and PCD remain clear. */
/* Read-only preflight used for stack guard slots and stack-page ownership. */
static int check_page_unmapped_locked(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint8_t physical_address_bits)
{
    uint64_t *table = 0;
    const unsigned int indexes[4] = {
        (unsigned int)((virtual_address >> 39) & 0x1FFu),
        (unsigned int)((virtual_address >> 30) & 0x1FFu),
        (unsigned int)((virtual_address >> 21) & 0x1FFu),
        (unsigned int)((virtual_address >> 12) & 0x1FFu)
    };
    unsigned int level;

    if (!valid_ops(ops) ||
        !valid_frame(pml4_physical, physical_address_bits) ||
        (virtual_address & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return NUS_X86_64_PT_INVALID_ARGUMENT;
    if (!canonical_48(virtual_address)) return NUS_X86_64_PT_NON_CANONICAL;
    if (ops->table_pointer(ops->context, pml4_physical, &table) != 0 ||
        table == 0)
        return NUS_X86_64_PT_BACKEND_FAILURE;

    for (level = 0u; level < 3u; ++level) {
        const uint64_t entry = table[indexes[level]];
        uint64_t physical;
        if ((entry & NUS_X86_64_PTE_PRESENT) == 0u)
            return NUS_X86_64_PT_OK;
        if ((entry & NUS_X86_64_PTE_LARGE) != 0u)
            return NUS_X86_64_PT_CONFLICT;
        if ((entry & NUS_X86_64_PTE_WRITABLE) == 0u)
            return NUS_X86_64_PT_CONFLICT;
        physical = entry & NUS_X86_64_PTE_ADDRESS_MASK;
        if (!valid_frame(physical, physical_address_bits) ||
            ops->table_pointer(ops->context, physical, &table) != 0 ||
            table == 0)
            return NUS_X86_64_PT_BACKEND_FAILURE;
    }
    return (table[indexes[3]] & NUS_X86_64_PTE_PRESENT) == 0u
        ? NUS_X86_64_PT_OK : NUS_X86_64_PT_ALREADY_MAPPED;
}

int nus_x86_64_pt_check_page_unmapped(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint8_t physical_address_bits)
{
    int status = acquire_guard(ops);
    if (status != NUS_X86_64_PT_OK) return status;
    status = check_page_unmapped_locked(
        ops, pml4_physical, virtual_address, physical_address_bits);
    release_guard(ops);
    return status;
}

int nus_x86_64_pt_map_kernel_stack_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t physical_address, uint8_t physical_address_bits)
{
    int status = acquire_guard(ops);
    if (status != NUS_X86_64_PT_OK) return status;
    status = map_page_locked(ops, pml4_physical, virtual_address,
        physical_address, physical_address_bits,
        NUS_X86_64_PTE_WRITABLE | NUS_X86_64_PTE_NO_EXECUTE, 0u);
    release_guard(ops);
    return status;
}

int nus_x86_64_pt_unmap_kernel_stack_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t expected_physical_address, uint8_t physical_address_bits)
{
    int status = acquire_guard(ops);
    if (status != NUS_X86_64_PT_OK) return status;
    status = unmap_page_locked(ops, pml4_physical, virtual_address,
        expected_physical_address, physical_address_bits,
        NUS_X86_64_PTE_WRITABLE | NUS_X86_64_PTE_NO_EXECUTE);
    release_guard(ops);
    return status;
}

/* User mappings set USER at every intermediate level and at the leaf. Existing
 * supervisor-only branches are rejected rather than silently widened. */
int nus_x86_64_pt_map_user_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t physical_address, uint8_t physical_address_bits,
    uint8_t writable, uint8_t executable)
{
    uint64_t flags = NUS_X86_64_PTE_USER;
    int status;
    if (writable > 1u || executable > 1u || (writable && executable))
        return NUS_X86_64_PT_INVALID_ARGUMENT;
    if (writable) flags |= NUS_X86_64_PTE_WRITABLE;
    if (!executable) flags |= NUS_X86_64_PTE_NO_EXECUTE;
    status = acquire_guard(ops);
    if (status != NUS_X86_64_PT_OK) return status;
    status = map_page_locked(ops, pml4_physical, virtual_address,
        physical_address, physical_address_bits, flags, NUS_X86_64_PTE_USER);
    release_guard(ops);
    return status;
}

int nus_x86_64_pt_unmap_user_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t expected_physical_address, uint8_t physical_address_bits,
    uint8_t writable, uint8_t executable)
{
    uint64_t flags = NUS_X86_64_PTE_USER;
    int status;
    if (writable > 1u || executable > 1u || (writable && executable))
        return NUS_X86_64_PT_INVALID_ARGUMENT;
    if (writable) flags |= NUS_X86_64_PTE_WRITABLE;
    if (!executable) flags |= NUS_X86_64_PTE_NO_EXECUTE;
    status = acquire_guard(ops);
    if (status != NUS_X86_64_PT_OK) return status;
    status = unmap_page_locked(ops, pml4_physical, virtual_address,
        expected_physical_address, physical_address_bits, flags);
    release_guard(ops);
    return status;
}
