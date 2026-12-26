/* SPDX-License-Identifier: Apache-2.0
 * NUSANTARA OS — Native PMM-backed x86-64 kernel stack mapping.
 */
#ifndef NUSANTARA_X86_64_KERNEL_STACK_PMM_H
#define NUSANTARA_X86_64_KERNEL_STACK_PMM_H

#include <stddef.h>
#include <stdint.h>
#include "../../memory/physical-frame-allocator.h"
#include "x86-page-table.h"
#include "x86-64-virtual-layout.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_X86_64_KERNEL_STACK_HIGHER_HALF NUS_X86_64_VA_KERNEL_STACK_BASE

typedef enum nus_x86_64_kernel_stack_status {
    NUS_X86_64_KERNEL_STACK_OK = 0,
    NUS_X86_64_KERNEL_STACK_INVALID_ARGUMENT = -1,
    NUS_X86_64_KERNEL_STACK_INVALID_RANGE = -2,
    NUS_X86_64_KERNEL_STACK_CAPACITY = -3,
    NUS_X86_64_KERNEL_STACK_PMM_FAILURE = -4,
    NUS_X86_64_KERNEL_STACK_MAP_FAILURE = -5,
    NUS_X86_64_KERNEL_STACK_UNMAP_FAILURE = -6,
    NUS_X86_64_KERNEL_STACK_CLEANUP_FAILURE = -7,
    NUS_X86_64_KERNEL_STACK_BUSY = -8,
    NUS_X86_64_KERNEL_STACK_GUARD_CONFLICT = -9
} nus_x86_64_kernel_stack_status;

/*
 * Zero-initialize the manager before its first init call. One instance manages
 * one thread stack. The caller owns the metadata arrays
 * and must serialize calls for this instance and the associated page tables.
 * frame_storage and mapped_storage each contain capacity entries.
 *
 * The page-table ops must provide a synchronous SMP-safe invalidation callback
 * if the address space can run on more than one CPU. Guard pages are reserved
 * by address-range policy and are deliberately never mapped by this manager.
 */
typedef struct nus_x86_64_kernel_stack_pmm {
    nusantara_os_physical_frame_allocator_t *pmm;
    const nus_x86_64_page_table_ops *page_table;
    uint64_t pml4_physical;
    uint8_t physical_address_bits;
    uint64_t stack_base;
    size_t page_count;
    size_t capacity;
    uint64_t *frame_storage;
    uint8_t *mapped_storage;
    uint8_t initialized;
    uint8_t active;
} nus_x86_64_kernel_stack_pmm_t;

int nus_x86_64_kernel_stack_pmm_init(
    nus_x86_64_kernel_stack_pmm_t *stack,
    nusantara_os_physical_frame_allocator_t *pmm,
    const nus_x86_64_page_table_ops *page_table,
    uint64_t pml4_physical,
    uint8_t physical_address_bits,
    uint64_t *frame_storage,
    uint8_t *mapped_storage,
    size_t capacity);

/* Map page_count pages beginning at stack_base, leaving one guard page on
 * either side unmapped. stack_base must be a canonical higher-half address. */
int nus_x86_64_kernel_stack_pmm_map(
    nus_x86_64_kernel_stack_pmm_t *stack,
    uint64_t stack_base,
    size_t page_count);

/* Retry-safe release. A failed unmap/free retains exact frame ownership and
 * state so the caller can retry without freeing a replacement mapping. */
int nus_x86_64_kernel_stack_pmm_unmap(
    nus_x86_64_kernel_stack_pmm_t *stack);

#ifdef __cplusplus
}
#endif
#endif
