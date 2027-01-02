/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-process-context.h"

#include <stddef.h>

nus_x86_64_syscall_context_status
nus_x86_64_resolve_syscall_process_context(
    const nusantara_os_process_manager_t *manager,
    const nusantara_os_scheduler_t *scheduler,
    const nusantara_os_task_t *current_task,
    nus_x86_64_syscall_process_context *out_context) {
    const nusantara_os_task_t *registered_task;
    const nusantara_os_process_t *match = NULL;
    size_t i;
    size_t matches = 0u;

    if (out_context == NULL) {
        return NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT;
    }

    /* Never leave a previous caller-visible identity/address space behind
     * when resolution fails. Callers must still check the status, but a
     * failed lookup now has a deterministic, fail-closed output. */
    *out_context = (nus_x86_64_syscall_process_context){0};

    if (manager == NULL || scheduler == NULL || current_task == NULL ||
        current_task->id == 0u) {
        return NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT;
    }

    registered_task = nusantara_os_scheduler_find(scheduler, current_task->id);
    if (registered_task == NULL || registered_task != current_task ||
        registered_task->state != NUSANTARA_OS_TASK_RUNNING) {
        return NUS_X86_64_SYSCALL_CONTEXT_TASK_NOT_CURRENT;
    }

    for (i = 0u; i < NUSANTARA_OS_PROCESS_MAX; ++i) {
        const nusantara_os_process_t *candidate = &manager->processes[i];
        if (candidate->state != NUSANTARA_OS_PROCESS_UNUSED &&
            candidate->scheduler_task_id == current_task->id) {
            match = candidate;
            ++matches;
        }
    }

    if (matches == 0u) {
        return NUS_X86_64_SYSCALL_CONTEXT_PROCESS_NOT_FOUND;
    }
    if (matches != 1u) {
        return NUS_X86_64_SYSCALL_CONTEXT_AMBIGUOUS_TASK;
    }
    if (match->state != NUSANTARA_OS_PROCESS_RUNNING) {
        return NUS_X86_64_SYSCALL_CONTEXT_PROCESS_NOT_RUNNING;
    }
    if (match->page_table_root == 0u ||
        (match->page_table_root & UINT64_C(0xfff)) != 0u ||
        match->page_table_root >= NUSANTARA_OS_PROCESS_PHYSICAL_LIMIT) {
        return NUS_X86_64_SYSCALL_CONTEXT_INVALID_ADDRESS_SPACE;
    }

    out_context->process_id = match->pid;
    out_context->scheduler_task_id = match->scheduler_task_id;
    out_context->pml4_physical = match->page_table_root;
    out_context->process_kind = match->kind;
    return NUS_X86_64_SYSCALL_CONTEXT_OK;
}
