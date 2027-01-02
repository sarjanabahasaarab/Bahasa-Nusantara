/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_USER_COPY_ASM_H
#define NUSANTARA_X86_64_NATIVE_USER_COPY_ASM_H
#include <stddef.h>
#include <stdint.h>
#include "native-user-copy-fixup.h"
#ifdef __cplusplus
extern "C" {
#endif
/*
 * Requires the caller to pin execution to the CPU owning scope and keep the
 * current address space stable for the complete call. The exception dispatcher
 * must be installed and configured with this same per-CPU scope.
 */
int nus_x86_64_copy_from_user_fault_scoped(
    nus_x86_64_user_copy_fault_scope *scope, void *destination,
    uint64_t source, size_t length);
int nus_x86_64_copy_to_user_fault_scoped(
    nus_x86_64_user_copy_fault_scope *scope, uint64_t destination,
    const void *source, size_t length);
#ifdef __cplusplus
}
#endif
#endif
