/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_ELF64_PMM_BACKEND_H
#define NUSANTARA_X86_64_NATIVE_ELF64_PMM_BACKEND_H
#include "native-elf64-loader.h"
#include "x86-page-table.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_ELF64_PMM_MAX_PAGES 4096u
typedef int (*nus_elf64_frame_allocate_fn)(void *, uint64_t *);
typedef int (*nus_elf64_frame_release_fn)(void *, uint64_t);
typedef int (*nus_elf64_frame_resolve_fn)(void *, uint64_t, uint8_t **);
typedef struct { uint64_t virtual_page; uint64_t physical_frame; uint8_t writable; uint8_t executable; uint8_t mapped; } nus_elf64_pmm_page;
typedef struct {
 void *context;
 nus_x86_64_page_table_ops *page_tables;
 uint64_t pml4_physical;
 uint8_t physical_address_bits;
 nus_elf64_frame_allocate_fn allocate_frame;
 nus_elf64_frame_release_fn release_frame;
 nus_elf64_frame_resolve_fn resolve_frame;
 void *frame_context;
 nus_elf64_pmm_page *pages;
 size_t page_capacity;
 size_t page_count;
 uint8_t active;
 uint8_t committed;
} nus_elf64_pmm_backend;
int nus_elf64_pmm_backend_init(nus_elf64_pmm_backend *, nus_x86_64_page_table_ops *, uint64_t, uint8_t, nus_elf64_frame_allocate_fn, nus_elf64_frame_release_fn, nus_elf64_frame_resolve_fn, void *, nus_elf64_pmm_page *, size_t);
void nus_elf64_pmm_backend_make_ops(nus_elf64_pmm_backend *, nus_elf64_loader_ops *);\n/* Retry-safe release after commit; metadata is retained on unmap/free failure. */\nint nus_elf64_pmm_backend_destroy(nus_elf64_pmm_backend *);
#ifdef __cplusplus
}
#endif
#endif
