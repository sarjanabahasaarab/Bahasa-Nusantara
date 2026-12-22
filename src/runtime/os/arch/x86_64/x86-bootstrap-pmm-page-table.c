/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-bootstrap-pmm-page-table.h"
#include <stddef.h>

static int resolve_table(void *opaque, uint64_t physical, uint64_t **entries)
{
    nus_x86_64_bootstrap_pmm_page_table *backend =
        (nus_x86_64_bootstrap_pmm_page_table *)opaque;
    if (backend == 0 || entries == 0 || backend->resolve == 0)
        return -1;
    *entries = 0;
    if (backend->resolve(backend->resolve_context, physical, entries) != 0 ||
        *entries == 0 ||
        ((uintptr_t)*entries & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return -1;
    return 0;
}

static int retry_pending_release(
    nus_x86_64_bootstrap_pmm_page_table *backend)
{
    if (backend->pending_release_frame == 0u) return 0;
    if (backend->release(backend->pending_release_frame) == 0u)
        return -1;
    backend->pending_release_frame = 0u;
    return 0;
}

static int allocate_table(void *opaque, uint64_t *physical, uint64_t **entries)
{
    nus_x86_64_bootstrap_pmm_page_table *backend =
        (nus_x86_64_bootstrap_pmm_page_table *)opaque;
    uint64_t frame;
    uint64_t *alias = 0;

    if (backend == 0 || physical == 0 || entries == 0 ||
        backend->allocate == 0 || backend->release == 0 ||
        backend->resolve == 0)
        return -1;
    *physical = 0u;
    *entries = 0;

    /* Do not obtain another frame until a previous rollback is complete. */
    if (retry_pending_release(backend) != 0) return -1;
    frame = backend->allocate();
    if (frame == 0u) return -1;
    if ((frame & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u) {
        if (backend->release(frame) == 0u)
            backend->pending_release_frame = frame;
        return -1;
    }

    if (backend->resolve(backend->resolve_context, frame, &alias) != 0 ||
        alias == 0 ||
        ((uintptr_t)alias & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u) {
        if (backend->release(frame) == 0u)
            backend->pending_release_frame = frame;
        return -1;
    }

    /* Volatile stores keep this freestanding: no hosted memset dependency. */
    {
        volatile uint64_t *words = (volatile uint64_t *)alias;
        size_t index;
        for (index = 0u; index < (size_t)(NUS_X86_64_PT_PAGE_SIZE / sizeof(uint64_t)); ++index)
            words[index] = 0u;
    }
    *physical = frame;
    *entries = alias;
    return 0;
}

static int release_table(void *opaque, uint64_t physical)
{
    nus_x86_64_bootstrap_pmm_page_table *backend =
        (nus_x86_64_bootstrap_pmm_page_table *)opaque;
    if (backend == 0 || backend->release == 0 || physical == 0u)
        return -1;
    if (backend->pending_release_frame == physical)
        return retry_pending_release(backend);
    return backend->release(physical) != 0u ? 0 : -1;
}

static void invalidate_page(void *opaque, uint64_t virtual_address)
{
    nus_x86_64_bootstrap_pmm_page_table *backend =
        (nus_x86_64_bootstrap_pmm_page_table *)opaque;
    if (backend != 0 && backend->invalidate != 0)
        backend->invalidate(backend->invalidate_context, virtual_address);
}

/* BSP-only synchronous invalidation: with no APs online, INVLPG on the
 * current CPU completes the address-space invalidation required here. */
static int invalidate_page_sync(void *opaque, uint64_t virtual_address)
{
    nus_x86_64_bootstrap_pmm_page_table *backend =
        (nus_x86_64_bootstrap_pmm_page_table *)opaque;
    if (backend == 0 || backend->invalidate == 0) return -1;
    backend->invalidate(backend->invalidate_context, virtual_address);
    return 0;
}

int nus_x86_64_bootstrap_pmm_page_table_init(
    nus_x86_64_bootstrap_pmm_page_table *backend,
    nus_x86_64_bootstrap_pmm_allocate_fn allocate,
    nus_x86_64_bootstrap_pmm_release_fn release,
    nus_x86_64_bootstrap_pmm_resolve_fn resolve,
    void *resolve_context,
    nus_x86_64_bootstrap_pmm_invalidate_fn invalidate,
    void *invalidate_context,
    nus_x86_64_page_table_ops *ops)
{
    if (backend == 0 || allocate == 0 || release == 0 || resolve == 0 ||
        invalidate == 0 || ops == 0 || backend->pending_release_frame != 0u)
        return -1;

    backend->allocate = allocate;
    backend->release = release;
    backend->resolve = resolve;
    backend->resolve_context = resolve_context;
    backend->invalidate = invalidate;
    backend->invalidate_context = invalidate_context;

    ops->context = backend;
    ops->table_pointer = resolve_table;
    ops->allocate_table = allocate_table;
    ops->release_table = release_table;
    ops->invalidate_page = invalidate_page;
    ops->invalidate_page_sync = invalidate_page_sync;
    return 0;
}
