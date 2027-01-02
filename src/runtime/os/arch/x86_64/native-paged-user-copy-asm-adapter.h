/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_PAGED_USER_COPY_ASM_ADAPTER_H
#define NUSANTARA_X86_64_NATIVE_PAGED_USER_COPY_ASM_ADAPTER_H
#include "native-paged-user-copy.h"
#include "native-user-copy-asm.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct nus_x86_64_paged_user_copy_asm_adapter {
    nus_x86_64_user_copy_fault_scope *scope;
    void *address_space_context;
    int (*acquire_address_space)(void *);
    void (*release_address_space)(void *);
    uint32_t initialized;
} nus_x86_64_paged_user_copy_asm_adapter;
/*
 * The adapter context must remain alive while a paged-copy operation uses it.
 * The scope must belong to the current CPU. Callers must pin execution to that
 * CPU and make acquire/release serialize page-table lifetime and prevent
 * migration/preemption for the entire copy operation.
 */
int nus_x86_64_paged_user_copy_asm_adapter_init(
    nus_x86_64_paged_user_copy_asm_adapter *,
    nus_x86_64_user_copy_fault_scope *, void *,
    int (*acquire_address_space)(void *),
    void (*release_address_space)(void *));
/* Assign these callbacks and adapter as context in paged_user_copy_ops. */
int nus_x86_64_paged_user_copy_asm_acquire(void *);
void nus_x86_64_paged_user_copy_asm_release(void *);
int nus_x86_64_paged_user_copy_asm_from_user(void *, void *, uint64_t, size_t);
int nus_x86_64_paged_user_copy_asm_to_user(void *, uint64_t, const void *, size_t);
#ifdef __cplusplus
}
#endif
#endif
