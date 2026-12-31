/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-entry-frame.h"

nus_x86_64_syscall_entry_frame_status
nus_x86_64_syscall_entry_frame_capture(
    const nus_x86_64_syscall_entry_frame_t *source,
    uint64_t user_rsp,
    nus_x86_64_syscall_entry_frame_t *snapshot) {
    if (source == NULL || snapshot == NULL ||
        ((uintptr_t)source & (uintptr_t)7u) != 0u ||
        ((uintptr_t)snapshot & (uintptr_t)7u) != 0u) {
        return NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT;
    }
    if (source->user_rip < NUS_X86_64_SYSCALL_USER_MIN ||
        source->user_rip >= NUS_X86_64_SYSCALL_USER_LIMIT ||
        user_rsp < NUS_X86_64_SYSCALL_USER_MIN ||
        user_rsp >= NUS_X86_64_SYSCALL_USER_LIMIT) {
        return NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE;
    }
    *snapshot = *source;
    return NUS_X86_64_ENTRY_FRAME_OK;
}
