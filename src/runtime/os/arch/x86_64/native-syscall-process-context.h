/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_SYSCALL_PROCESS_CONTEXT_H
#define NUSANTARA_X86_64_NATIVE_SYSCALL_PROCESS_CONTEXT_H

#include <stdint.h>
#include "process.h"
#include "scheduler.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nus_x86_64_syscall_context_status {
    NUS_X86_64_SYSCALL_CONTEXT_OK = 0,
    NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT,
    NUS_X86_64_SYSCALL_CONTEXT_TASK_NOT_CURRENT,
    NUS_X86_64_SYSCALL_CONTEXT_PROCESS_NOT_FOUND,
    NUS_X86_64_SYSCALL_CONTEXT_PROCESS_NOT_RUNNING,
    NUS_X86_64_SYSCALL_CONTEXT_AMBIGUOUS_TASK,
    NUS_X86_64_SYSCALL_CONTEXT_INVALID_ADDRESS_SPACE
} nus_x86_64_syscall_context_status;

typedef struct nus_x86_64_syscall_process_context {
    uint64_t process_id;
    uint64_t scheduler_task_id;
    uint64_t pml4_physical;
    nusantara_os_process_kind_t process_kind;
} nus_x86_64_syscall_process_context;

/*
 * Resolve a syscall's process/address-space identity from the scheduler's
 * currently running task. The caller must invoke this on the scheduler-owning
 * CPU while process-table and scheduler mutations are serialized. This
 * function does not switch CR3, acquire locks, or retain object lifetimes.
 */
nus_x86_64_syscall_context_status
nus_x86_64_resolve_syscall_process_context(
    const nusantara_os_process_manager_t *process_manager,
    const nusantara_os_scheduler_t *scheduler,
    const nusantara_os_task_t *current_task,
    nus_x86_64_syscall_process_context *out_context);

#ifdef __cplusplus
}
#endif
#endif
