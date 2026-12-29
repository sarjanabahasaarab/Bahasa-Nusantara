/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/elf64-space-backend.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int table_pointer(void *c, uint64_t p, uint64_t **e)
{ (void)c; (void)p; *e = 0; return -1; }
static int allocate_table(void *c, uint64_t *p, uint64_t **e)
{ (void)c; (void)p; (void)e; return -1; }
static int release_table(void *c, uint64_t p)
{ (void)c; (void)p; return 0; }
static int invalidate_sync(void *c, uint64_t v)
{ (void)c; (void)v; return 0; }
static unsigned roots_created;
static unsigned roots_destroyed;
static int create_root(void *c, uint64_t id, uint64_t *root)
{ (void)c; (void)id; ++roots_created; *root = UINT64_C(0x1000); return 0; }
static int destroy_root(void *c, uint64_t id, uint64_t root)
{ (void)c; (void)id; (void)root; ++roots_destroyed; return 0; }

int main(void)
{
    nusantara_os_physical_frame_allocator_t pmm;
    nus_x86_64_page_table_ops pt;
    nus_x86_64_bootstrap_direct_map direct;
    nus_x86_64_elf64_space_backend backend;
    nus_x86_64_elf64_owned_page pages[8];
    nus_x86_64_elf64_load_ops loader;
    memset(&pmm, 0, sizeof(pmm));
    memset(&pt, 0, sizeof(pt));
    memset(&direct, 0, sizeof(direct));
    memset(&backend, 0, sizeof(backend));
    memset(pages, 0xA5, sizeof(pages));
    memset(&loader, 0, sizeof(loader));

    pmm.initialized = 1u;
    pt.table_pointer = table_pointer;
    pt.allocate_table = allocate_table;
    pt.release_table = release_table;
    pt.invalidate_page_sync = invalidate_sync;
    direct.virtual_base = NUS_X86_64_BOOTSTRAP_DIRECT_MAP_BASE;
    direct.physical_limit = NUS_X86_64_BOOTSTRAP_DIRECT_MAP_LIMIT;

    assert(nus_x86_64_elf64_space_backend_init(
        &backend, &pmm, &pt, &direct, 48u, 0,
        create_root, destroy_root, pages, 8u) == 0);
    assert(backend.initialized == 1u);
    assert(backend.page_capacity == 8u);
    assert(backend.physical_address_bits == 48u);
    assert(backend.page_count == 0u && backend.space_created == 0u);
    for (size_t i = 0u; i < 8u; ++i) {
        assert(pages[i].physical_address == 0u);
        assert(pages[i].mapped == 0u);
    }

    assert(nus_x86_64_elf64_space_backend_get_ops(&backend, &loader) == 0);
    assert(loader.context == &backend);
    assert(loader.create_space != 0 && loader.destroy_space != 0);
    assert(loader.allocate_page != 0 && loader.release_page != 0);
    assert(loader.map_user_page != 0);
    assert(loader.create_space(loader.context, 77u) == 0);
    assert(backend.space_created == 1u && backend.pml4_physical == 0x1000u);
    assert(loader.create_space(loader.context, 78u) != 0);
    assert(loader.destroy_space(loader.context, 77u) == 0);
    assert(backend.space_created == 0u && backend.pml4_physical == 0u);
    assert(roots_created == 1u && roots_destroyed == 1u);

    assert(nus_x86_64_elf64_space_backend_init(
        &backend, &pmm, &pt, &direct, 11u, 0,
        create_root, destroy_root, pages, 8u) != 0);
    assert(nus_x86_64_elf64_space_backend_init(
        &backend, &pmm, &pt, &direct, 48u, 0,
        create_root, destroy_root, pages, 0u) != 0);
    pt.invalidate_page_sync = 0;
    assert(nus_x86_64_elf64_space_backend_init(
        &backend, &pmm, &pt, &direct, 48u, 0,
        create_root, destroy_root, pages, 8u) != 0);

    puts("[LULUS] Phase 696 native ELF64 address-space backend contract.");
    return 0;
}
