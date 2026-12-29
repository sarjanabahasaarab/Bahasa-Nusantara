/* SPDX-License-Identifier: Apache-2.0 */
#include "elf64-space-backend.h"

static int valid_frame(uint64_t physical, uint8_t bits)
{
    return physical != 0u && bits >= 12u && bits <= 52u &&
           (physical & (NUS_X86_64_PT_PAGE_SIZE - 1u)) == 0u &&
           (physical & ~NUS_X86_64_PTE_ADDRESS_MASK) == 0u &&
           (bits == 52u || (physical >> bits) == 0u);
}

static int retry_pending_release(nus_x86_64_elf64_space_backend *backend)
{
    if (backend->pending_release_frame == 0u) return 0;
    if (nusantara_os_pmm_free(backend->pmm,
            backend->pending_release_frame) != NUSANTARA_OS_PMM_OK)
        return -1;
    backend->pending_release_frame = 0u;
    return 0;
}

static int create_space(void *context, uint64_t id)
{
    nus_x86_64_elf64_space_backend *backend =
        (nus_x86_64_elf64_space_backend *)context;
    uint64_t root = 0u;

    if (backend == 0 || backend->initialized == 0u || id == 0u ||
        backend->space_created != 0u || backend->page_count != 0u ||
        retry_pending_release(backend) != 0)
        return -1;
    if (backend->create_root(backend->lifecycle_context, id, &root) != 0)
        return -1;
    if (!valid_frame(root, backend->physical_address_bits)) {
        (void)backend->destroy_root(backend->lifecycle_context, id, root);
        return -1;
    }

    backend->address_space_id = id;
    backend->pml4_physical = root;
    backend->space_created = 1u;
    return 0;
}

static int allocate_page(void *context, uint64_t *physical, uint8_t **alias)
{
    nus_x86_64_elf64_space_backend *backend =
        (nus_x86_64_elf64_space_backend *)context;
    uint64_t frame = 0u;
    uintptr_t address = (uintptr_t)0u;

    if (backend == 0 || physical == 0 || alias == 0 ||
        backend->initialized == 0u || backend->space_created == 0u)
        return -1;
    *physical = 0u;
    *alias = 0;
    if (retry_pending_release(backend) != 0) return -1;
    if (nusantara_os_pmm_allocate(backend->pmm, &frame) !=
        NUSANTARA_OS_PMM_OK)
        return -1;
    if (!valid_frame(frame, backend->physical_address_bits) ||
        nus_x86_64_bootstrap_direct_map_resolve_range(
            backend->direct_map, frame, NUS_X86_64_PT_PAGE_SIZE,
            NUS_X86_64_PT_PAGE_SIZE, &address) != 0) {
        if (nusantara_os_pmm_free(backend->pmm, frame) !=
            NUSANTARA_OS_PMM_OK)
            backend->pending_release_frame = frame;
        return -1;
    }
    *physical = frame;
    *alias = (uint8_t *)address;
    return 0;
}

static int release_page(void *context, uint64_t physical)
{
    nus_x86_64_elf64_space_backend *backend =
        (nus_x86_64_elf64_space_backend *)context;
    if (backend == 0 || backend->initialized == 0u ||
        !valid_frame(physical, backend->physical_address_bits))
        return -1;
    if (backend->pending_release_frame == physical)
        return retry_pending_release(backend);
    if (nusantara_os_pmm_free(backend->pmm, physical) ==
        NUSANTARA_OS_PMM_OK)
        return 0;
    /* Preserve ownership when the loader's rollback release fails. */
    if (backend->pending_release_frame == 0u)
        backend->pending_release_frame = physical;
    return -1;
}

static int map_user_page(
    void *context, uint64_t id, uint64_t virtual_address,
    uint64_t physical_address, uint8_t writable, uint8_t executable)
{
    nus_x86_64_elf64_space_backend *backend =
        (nus_x86_64_elf64_space_backend *)context;
    int status;

    if (backend == 0 || backend->initialized == 0u ||
        backend->space_created == 0u || backend->address_space_id != id ||
        !valid_frame(physical_address, backend->physical_address_bits) || writable > 1u || executable > 1u ||
        (writable != 0u && executable != 0u) ||
        backend->page_count >= backend->page_capacity)
        return -1;

    status = nus_x86_64_pt_map_user_page(
        backend->page_table, backend->pml4_physical, virtual_address,
        physical_address, backend->physical_address_bits, writable, executable);
    if (status != NUS_X86_64_PT_OK) return -1;

    backend->pages[backend->page_count].virtual_address = virtual_address;
    backend->pages[backend->page_count].physical_address = physical_address;
    backend->pages[backend->page_count].writable = writable;
    backend->pages[backend->page_count].executable = executable;
    backend->pages[backend->page_count].mapped = 1u;
    ++backend->page_count;
    return 0;
}

static int destroy_space(void *context, uint64_t id)
{
    nus_x86_64_elf64_space_backend *backend =
        (nus_x86_64_elf64_space_backend *)context;

    if (backend == 0 || backend->initialized == 0u ||
        backend->space_created == 0u || backend->address_space_id != id)
        return -1;
    if (retry_pending_release(backend) != 0) return -1;

    while (backend->page_count != 0u) {
        nus_x86_64_elf64_owned_page *page =
            &backend->pages[backend->page_count - 1u];

        if (page->mapped != 0u) {
            int unmap_status = nus_x86_64_pt_unmap_user_page(
                backend->page_table, backend->pml4_physical,
                page->virtual_address, page->physical_address,
                backend->physical_address_bits,
                page->writable, page->executable);
            /* NOT_MAPPED is safe to retry after an earlier unmap removed the
             * leaf but failed while pruning an empty intermediate table. */
            if (unmap_status != NUS_X86_64_PT_OK &&
                unmap_status != NUS_X86_64_PT_NOT_MAPPED)
                return -1;
            page->mapped = 0u;
        }

        if (nusantara_os_pmm_free(backend->pmm, page->physical_address) !=
            NUSANTARA_OS_PMM_OK)
            return -1;
        page->virtual_address = 0u;
        page->physical_address = 0u;
        page->writable = 0u;
        page->executable = 0u;
        page->mapped = 0u;
        --backend->page_count;
    }

    if (backend->destroy_root(backend->lifecycle_context, id,
            backend->pml4_physical) != 0)
        return -1;
    backend->address_space_id = 0u;
    backend->pml4_physical = 0u;
    backend->space_created = 0u;
    return 0;
}

int nus_x86_64_elf64_space_backend_init(
    nus_x86_64_elf64_space_backend *backend,
    nusantara_os_physical_frame_allocator_t *pmm,
    const nus_x86_64_page_table_ops *page_table,
    const nus_x86_64_bootstrap_direct_map *direct_map,
    uint8_t physical_address_bits,
    void *lifecycle_context,
    nus_x86_64_elf64_create_root_fn create_root,
    nus_x86_64_elf64_destroy_root_fn destroy_root,
    nus_x86_64_elf64_owned_page *pages,
    size_t page_capacity)
{
    if (backend == 0 || pmm == 0 || pmm->initialized == 0u ||
        page_table == 0 || page_table->table_pointer == 0 ||
        page_table->allocate_table == 0 || page_table->release_table == 0 ||
        page_table->invalidate_page_sync == 0 || direct_map == 0 ||
        direct_map->physical_limit < NUS_X86_64_PT_PAGE_SIZE ||
        physical_address_bits < 12u || physical_address_bits > 52u ||
        create_root == 0 || destroy_root == 0 || pages == 0 ||
        page_capacity == 0u ||
        page_capacity > SIZE_MAX / sizeof(*pages) ||
        ((page_table->acquire_mutation_guard == 0) !=
         (page_table->release_mutation_guard == 0)) ||
        backend->space_created != 0u || backend->page_count != 0u ||
        backend->pending_release_frame != 0u)
        return -1;

    backend->pmm = pmm;
    backend->page_table = page_table;
    backend->direct_map = direct_map;
    backend->lifecycle_context = lifecycle_context;
    backend->create_root = create_root;
    backend->destroy_root = destroy_root;
    backend->pages = pages;
    backend->page_capacity = page_capacity;
    backend->page_count = 0u;
    backend->address_space_id = 0u;
    backend->pml4_physical = 0u;
    backend->pending_release_frame = 0u;
    backend->physical_address_bits = physical_address_bits;
    backend->space_created = 0u;
    backend->initialized = 1u;
    for (size_t i = 0u; i < page_capacity; ++i) {
        pages[i].virtual_address = 0u;
        pages[i].physical_address = 0u;
        pages[i].writable = 0u;
        pages[i].executable = 0u;
        pages[i].mapped = 0u;
    }
    return 0;
}

int nus_x86_64_elf64_space_backend_get_ops(
    nus_x86_64_elf64_space_backend *backend,
    nus_x86_64_elf64_load_ops *ops)
{
    if (backend == 0 || ops == 0 || backend->initialized == 0u)
        return -1;
    ops->context = backend;
    ops->create_space = create_space;
    ops->destroy_space = destroy_space;
    ops->allocate_page = allocate_page;
    ops->release_page = release_page;
    ops->map_user_page = map_user_page;
    return 0;
}
