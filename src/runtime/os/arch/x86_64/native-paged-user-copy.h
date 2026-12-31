/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_PAGED_USER_COPY_H
#define NUSANTARA_X86_64_NATIVE_PAGED_USER_COPY_H
#include "native-user-memory.h"
#include "native-user-page-validation.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct nus_x86_64_paged_user_copy_ops {
    void *context;
    const nus_x86_64_page_table_ops *page_table;
    uint64_t pml4_physical;
    uint8_t physical_address_bits;
    int (*acquire_address_space)(void *);
    void (*release_address_space)(void *);
    int (*copy_from_user_fault_safe)(void *, void *, uint64_t, size_t);
    int (*copy_to_user_fault_safe)(void *, uint64_t, const void *, size_t);
} nus_x86_64_paged_user_copy_ops;
/*
 * These entry points serialize address-space lifetime across page-table
 * validation and the fault-safe transfer. The acquire callback must prevent
 * unmap/remap and root destruction until release. Copy callbacks must recover
 * from user access faults and return nonzero on any incomplete transfer.
 */
nus_x86_64_user_memory_status nus_x86_64_copy_from_user_paged(
    const nus_x86_64_paged_user_copy_ops *, void *, uint64_t, size_t);
nus_x86_64_user_memory_status nus_x86_64_copy_to_user_paged(
    const nus_x86_64_paged_user_copy_ops *, uint64_t, const void *, size_t);
#ifdef __cplusplus
}
#endif
#endif
