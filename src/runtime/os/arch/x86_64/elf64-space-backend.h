/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_ELF64_SPACE_BACKEND_H
#define NUSANTARA_X86_64_ELF64_SPACE_BACKEND_H

#include <stddef.h>
#include <stdint.h>
#include "../../memory/physical-frame-allocator.h"
#include "elf64-load.h"
#include "x86-page-table.h"
#include "x86-bootstrap-direct-map.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_x86_64_elf64_owned_page {
    uint64_t virtual_address;
    uint64_t physical_address;
    uint8_t writable;
    uint8_t executable;
    uint8_t mapped;
} nus_x86_64_elf64_owned_page;

/* Platform lifecycle hooks create/destroy an inactive PML4 root. The create
 * hook must install the kernel's supervisor-only higher-half entries before
 * returning. The destroy hook is called only after every tracked user page
 * has been synchronously unmapped and its data frame released. */
typedef int (*nus_x86_64_elf64_create_root_fn)(
    void *context, uint64_t address_space_id, uint64_t *pml4_physical);
typedef int (*nus_x86_64_elf64_destroy_root_fn)(
    void *context, uint64_t address_space_id, uint64_t pml4_physical);

typedef struct nus_x86_64_elf64_space_backend {
    nusantara_os_physical_frame_allocator_t *pmm;
    const nus_x86_64_page_table_ops *page_table;
    const nus_x86_64_bootstrap_direct_map *direct_map;
    void *lifecycle_context;
    nus_x86_64_elf64_create_root_fn create_root;
    nus_x86_64_elf64_destroy_root_fn destroy_root;
    nus_x86_64_elf64_owned_page *pages;
    size_t page_capacity;
    size_t page_count;
    uint64_t address_space_id;
    uint64_t pml4_physical;
    uint64_t pending_release_frame;
    uint8_t physical_address_bits;
    uint8_t initialized;
    uint8_t space_created;
} nus_x86_64_elf64_space_backend;

/* Caller zero-initializes backend and page metadata. Calls on one backend
 * must be externally serialized. Page-table operations must provide
 * invalidate_page_sync for SMP-safe user mapping teardown. */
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
    size_t page_capacity);

/* Exposes the callbacks consumed by Phase 695's transactional ELF loader. */
int nus_x86_64_elf64_space_backend_get_ops(
    nus_x86_64_elf64_space_backend *backend,
    nus_x86_64_elf64_load_ops *ops);

#ifdef __cplusplus
}
#endif
#endif
