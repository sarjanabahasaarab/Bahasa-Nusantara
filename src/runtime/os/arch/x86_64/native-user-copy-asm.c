/* SPDX-License-Identifier: Apache-2.0 */
#include "native-user-copy-asm.h"

extern int nus_x86_64_copy_bytes_from_user_asm(void *, const void *, size_t);
extern int nus_x86_64_copy_bytes_to_user_asm(void *, const void *, size_t);
extern const unsigned char nus_x86_64_copy_from_user_fault_ip[];
extern const unsigned char nus_x86_64_copy_from_user_fixup_ip[];
extern const unsigned char nus_x86_64_copy_to_user_fault_ip[];
extern const unsigned char nus_x86_64_copy_to_user_fixup_ip[];

static int valid_scope(nus_x86_64_user_copy_fault_scope *scope,
                       const void *kernel_buffer, uint64_t user_address,
                       size_t length) {
    if (scope == 0 || kernel_buffer == 0 || user_address == 0u ||
        length == 0u || length > UINT64_MAX - user_address)
        return 0;
    return 1;
}

int nus_x86_64_copy_from_user_fault_scoped(
    nus_x86_64_user_copy_fault_scope *scope, void *destination,
    uint64_t source, size_t length) {
    int status;
    if (length == 0u) return 0;
    if (!valid_scope(scope, destination, source, length)) return -1;
    if (nus_x86_64_user_copy_scope_begin(
            scope, (uint64_t)(uintptr_t)nus_x86_64_copy_from_user_fault_ip,
            (uint64_t)(uintptr_t)nus_x86_64_copy_from_user_fixup_ip,
            source, (uint64_t)length, NUS_X86_64_USER_COPY_READ) !=
        NUS_X86_64_USER_COPY_FIXUP_OK) return -1;
    status = nus_x86_64_copy_bytes_from_user_asm(
        destination, (const void *)(uintptr_t)source, length);
    if (scope->active)
        (void)nus_x86_64_user_copy_scope_end(scope);
    return status;
}

int nus_x86_64_copy_to_user_fault_scoped(
    nus_x86_64_user_copy_fault_scope *scope, uint64_t destination,
    const void *source, size_t length) {
    int status;
    if (length == 0u) return 0;
    if (!valid_scope(scope, source, destination, length)) return -1;
    if (nus_x86_64_user_copy_scope_begin(
            scope, (uint64_t)(uintptr_t)nus_x86_64_copy_to_user_fault_ip,
            (uint64_t)(uintptr_t)nus_x86_64_copy_to_user_fixup_ip,
            destination, (uint64_t)length, NUS_X86_64_USER_COPY_WRITE) !=
        NUS_X86_64_USER_COPY_FIXUP_OK) return -1;
    status = nus_x86_64_copy_bytes_to_user_asm(
        (void *)(uintptr_t)destination, source, length);
    if (scope->active)
        (void)nus_x86_64_user_copy_scope_end(scope);
    return status;
}
