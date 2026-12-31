/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_SYSCALL_ENTRY_FRAME_H
#define NUSANTARA_X86_64_SYSCALL_ENTRY_FRAME_H

#include <stddef.h>
#include <stdint.h>
#include "native-syscall-cpu-local.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Exact stack image after syscall_entry pushes RCX, R11, RBX, then RDX.
 * At the final RSP the fields are therefore ordered RDX, RBX, R11, RCX.
 * RAX (syscall number), RDI and RSI are deliberately not part of this image.
 */
typedef struct nus_x86_64_syscall_entry_frame {
    uint64_t saved_rdx;
    uint64_t saved_rbx;
    uint64_t user_rflags;
    uint64_t user_rip;
} nus_x86_64_syscall_entry_frame_t;

typedef enum nus_x86_64_syscall_entry_frame_status {
    NUS_X86_64_ENTRY_FRAME_OK = 0,
    NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT,
    NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE
} nus_x86_64_syscall_entry_frame_status;

_Static_assert(sizeof(nus_x86_64_syscall_entry_frame_t) == 32u,
    "syscall entry frame must contain four qwords");
_Static_assert(offsetof(nus_x86_64_syscall_entry_frame_t, saved_rdx) == 0u,
    "saved RDX must be at [RSP+0]");
_Static_assert(offsetof(nus_x86_64_syscall_entry_frame_t, saved_rbx) == 8u,
    "saved RBX must be at [RSP+8]");
_Static_assert(offsetof(nus_x86_64_syscall_entry_frame_t, user_rflags) == 16u,
    "saved R11/user RFLAGS must be at [RSP+16]");
_Static_assert(offsetof(nus_x86_64_syscall_entry_frame_t, user_rip) == 24u,
    "saved RCX/user RIP must be at [RSP+24]");

/*
 * Copy the assembly-owned frame into a C-owned snapshot after validating the
 * user return addresses. The caller must already be on the kernel stack and
 * must keep the source frame mapped and stable for the duration of this call.
 * This routine does not execute SYSCALL/SYSRET, touch GS, or dispatch syscalls.
 */
nus_x86_64_syscall_entry_frame_status
nus_x86_64_syscall_entry_frame_capture(
    const nus_x86_64_syscall_entry_frame_t *source,
    uint64_t user_rsp,
    nus_x86_64_syscall_entry_frame_t *snapshot);

#ifdef __cplusplus
}
#endif
#endif
