/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-page-table-pmm.h"
#include <string.h>

static int table_pointer(void *context, uint64_t physical, uint64_t **entries)
{
    nus_x86_64_page_table_pmm *backend =
        (nus_x86_64_page_table_pmm *)context;
    if (backend == 0 || entries == 0 || backend->resolve == 0)
        return -1;
    *entries = 0;
    if (backend->resolve(backend->resolve_context, physical, entries) != 0 ||
        *entries == 0 ||
        ((uintptr_t)*entries & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u)
        return -1;
    return 0;
}

static int retry_pending_release(nus_x86_64_page_table_pmm *backend)
{
    if (backend->pending_release_frame == 0u) return 0;
    if (nusantara_os_pmm_free(backend->pmm,
            backend->pending_release_frame) != NUSANTARA_OS_PMM_OK)
        return -1;
    backend->pending_release_frame = 0u;
    return 0;
}

static int allocate_table(void *context, uint64_t *physical, uint64_t **entries)
{
    nus_x86_64_page_table_pmm *backend =
        (nus_x86_64_page_table_pmm *)context;
    uint64_t frame = 0u;
    uint64_t *alias = 0;

    if (backend == 0 || physical == 0 || entries == 0 || backend->pmm == 0 ||
        backend->resolve == 0)
        return -1;
    *physical = 0u;
    *entries = 0u;

    /* Never allocate another table while an earlier frame rollback is pending. */
    if (retry_pending_release(backend) != 0) return -1;
    if (nusantara_os_pmm_allocate(backend->pmm, &frame) !=
        NUSANTARA_OS_PMM_OK)
        return -1;
    if (backend->resolve(backend->resolve_context, frame, &alias) != 0 ||
        alias == 0 ||
        ((uintptr_t)alias & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u) {
        if (nusantara_os_pmm_free(backend->pmm, frame) !=
            NUSANTARA_OS_PMM_OK)
            backend->pending_release_frame = frame;
        return -1;
    }
    memset(alias, 0, (size_t)NUS_X86_64_PT_PAGE_SIZE);
    *physical = frame;
    *entries = alias;
    return 0;
}

static int release_table(void *context, uint64_t physical)
{
    nus_x86_64_page_table_pmm *backend =
        (nus_x86_64_page_table_pmm *)context;
    if (backend == 0 || backend->pmm == 0) return -1;
    if (backend->pending_release_frame == physical)
        return retry_pending_release(backend);
    return nusantara_os_pmm_free(backend->pmm, physical) ==
        NUSANTARA_OS_PMM_OK ? 0 : -1;
}

static void invalidate_page(void *context, uint64_t virtual_address)
{
    nus_x86_64_page_table_pmm *backend =
        (nus_x86_64_page_table_pmm *)context;
    if (backend != 0 && backend->invalidate != 0)
        backend->invalidate(backend->invalidate_context, virtual_address);
}

int nus_x86_64_page_table_pmm_init(
    nus_x86_64_page_table_pmm *backend,
    nusantara_os_physical_frame_allocator_t *pmm,
    nus_x86_64_pt_resolve_table_fn resolve,
    void *resolve_context,
    nus_x86_64_pt_invalidate_fn invalidate,
    void *invalidate_context,
    nus_x86_64_page_table_ops *ops)
{
    if (backend == 0 || pmm == 0 || resolve == 0 || invalidate == 0 ||
        ops == 0)
        return -1;

    /* Do not erase a frame identity whose rollback has not completed. */
    if (backend->pending_release_frame != 0u) return -1;
    if (pmm->initialized == 0u) return -1;

    backend->pmm = pmm;
    backend->resolve = resolve;
    backend->resolve_context = resolve_context;
    backend->invalidate = invalidate;
    backend->invalidate_context = invalidate_context;
    ops->context = backend;
    ops->table_pointer = table_pointer;
    ops->allocate_table = allocate_table;
    ops->release_table = release_table;
    ops->invalidate_page = invalidate_page;
    return 0;
}
