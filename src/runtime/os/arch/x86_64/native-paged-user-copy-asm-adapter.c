/* SPDX-License-Identifier: Apache-2.0 */
#include "native-paged-user-copy-asm-adapter.h"

#define ADAPTER_MAGIC UINT32_C(0x4e555041)

int nus_x86_64_paged_user_copy_asm_adapter_init(
    nus_x86_64_paged_user_copy_asm_adapter *a,
    nus_x86_64_user_copy_fault_scope *scope, void *context,
    int (*acquire)(void *), void (*release)(void *)) {
    if (a == 0 || scope == 0 || acquire == 0 || release == 0 ||
        scope->magic != UINT32_C(0x4e554346) || scope->active != 0u)
        return -1;
    a->scope = scope;
    a->address_space_context = context;
    a->acquire_address_space = acquire;
    a->release_address_space = release;
    a->initialized = ADAPTER_MAGIC;
    return 0;
}

static nus_x86_64_paged_user_copy_asm_adapter *get_adapter(void *p) {
    nus_x86_64_paged_user_copy_asm_adapter *a =
        (nus_x86_64_paged_user_copy_asm_adapter *)p;
    return a != 0 && a->initialized == ADAPTER_MAGIC &&
        a->scope != 0 && a->scope->magic == UINT32_C(0x4e554346) ? a : 0;
}

int nus_x86_64_paged_user_copy_asm_acquire(void *p) {
    nus_x86_64_paged_user_copy_asm_adapter *a = get_adapter(p);
    return a == 0 ? -1 : a->acquire_address_space(a->address_space_context);
}

void nus_x86_64_paged_user_copy_asm_release(void *p) {
    nus_x86_64_paged_user_copy_asm_adapter *a = get_adapter(p);
    if (a != 0) a->release_address_space(a->address_space_context);
}

int nus_x86_64_paged_user_copy_asm_from_user(
    void *p, void *destination, uint64_t source, size_t length) {
    nus_x86_64_paged_user_copy_asm_adapter *a = get_adapter(p);
    return a == 0 ? -1 : nus_x86_64_copy_from_user_fault_scoped(
        a->scope, destination, source, length);
}

int nus_x86_64_paged_user_copy_asm_to_user(
    void *p, uint64_t destination, const void *source, size_t length) {
    nus_x86_64_paged_user_copy_asm_adapter *a = get_adapter(p);
    return a == 0 ? -1 : nus_x86_64_copy_to_user_fault_scoped(
        a->scope, destination, source, length);
}
