/* SPDX-License-Identifier: Apache-2.0 */
#include "memory-backend.h"

static int backend_valid(const nusantara_arm64_memory_backend_t *backend)
{
    return backend != 0 && backend->initialized != 0u &&
           backend->physical_allocator != 0 &&
           backend->physical_allocator->initialized != 0u &&
           backend->platform.map_frame != 0;
}

static int allocate_table(void *context, uint64_t *physical_address)
{
    nusantara_arm64_memory_backend_t *backend =
        (nusantara_arm64_memory_backend_t *)context;
    uint64_t physical = 0u;
    if (!backend_valid(backend) || physical_address == 0)
        return 0;
    if (nusantara_os_pmm_allocate(backend->physical_allocator, &physical) !=
        NUSANTARA_OS_PMM_OK)
        return 0;
    if ((physical & (NUSANTARA_OS_PAGE_SIZE - 1u)) != 0u ||
        (physical & ~NUSANTARA_OS_VMM_DESCRIPTOR_ADDR) != 0u) {
        (void)nusantara_os_pmm_free(backend->physical_allocator, physical);
        return 0;
    }
    *physical_address = physical;
    return 1;
}

static void *map_table(void *context, uint64_t physical_address)
{
    nusantara_arm64_memory_backend_t *backend =
        (nusantara_arm64_memory_backend_t *)context;
    if (!backend_valid(backend) ||
        (physical_address & (NUSANTARA_OS_PAGE_SIZE - 1u)) != 0u ||
        (physical_address & ~NUSANTARA_OS_VMM_DESCRIPTOR_ADDR) != 0u)
        return 0;
    return backend->platform.map_frame(backend->platform.context,
                                       physical_address);
}

static void free_table(void *context, uint64_t physical_address)
{
    nusantara_arm64_memory_backend_t *backend =
        (nusantara_arm64_memory_backend_t *)context;
    if (!backend_valid(backend)) return;
    (void)nusantara_os_pmm_free(backend->physical_allocator, physical_address);
}

static void invalidate_page(void *context, uint64_t virtual_address)
{
    nusantara_arm64_memory_backend_t *backend =
        (nusantara_arm64_memory_backend_t *)context;
    if (backend_valid(backend) && backend->platform.invalidate_page != 0)
        backend->platform.invalidate_page(backend->platform.context,
                                          virtual_address);
}

int nusantara_arm64_memory_backend_init(
    nusantara_arm64_memory_backend_t *backend,
    nusantara_os_physical_frame_allocator_t *physical_allocator,
    const nusantara_arm64_memory_backend_platform_ops_t *platform_ops)
{
    if (backend == 0 || physical_allocator == 0 ||
        physical_allocator->initialized == 0u || platform_ops == 0 ||
        platform_ops->map_frame == 0)
        return 0;
    backend->physical_allocator = physical_allocator;
    backend->platform = *platform_ops;
    backend->initialized = 1u;
    return 1;
}

nusantara_os_vmm_ops_t nusantara_arm64_memory_backend_vmm_ops(
    nusantara_arm64_memory_backend_t *backend)
{
    nusantara_os_vmm_ops_t ops = {0};
    if (backend == 0) return ops;
    ops.context = backend;
    ops.alloc_table = allocate_table;
    ops.map_table = map_table;
    ops.free_table = free_table;
    ops.invalidate_page = invalidate_page;
    return ops;
}
