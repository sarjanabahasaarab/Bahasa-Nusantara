/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "native-syscall-process-context.h"

int main(void) {
    nusantara_os_process_manager_t manager;
    nusantara_os_scheduler_t scheduler;
    nusantara_os_task_t *task = NULL;
    nus_x86_64_syscall_process_context context;
    uint64_t pid = 0u;
    uint64_t task_id = 0u;

    memset(&context, 0, sizeof(context));
    nusantara_os_process_manager_init(&manager);
    nusantara_os_scheduler_init(&scheduler);

    assert(nusantara_os_scheduler_add(&scheduler, 0x8000u, NULL, 10u,
                                      &task_id) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_process_create(&manager, 0u, task_id, 0x1000u,
                                       NUSANTARA_OS_PROCESS_USER, &pid) ==
           NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_ready(&manager, pid) == NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_running(&manager, pid) == NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_scheduler_schedule(&scheduler, &task) == NUSANTARA_OS_SCHEDULER_OK);
    assert(task != NULL && task->id == task_id);

    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, task, &context) == NUS_X86_64_SYSCALL_CONTEXT_OK);
    assert(context.process_id == pid);
    assert(context.scheduler_task_id == task_id);
    assert(context.pml4_physical == 0x1000u);
    assert(context.process_kind == NUSANTARA_OS_PROCESS_USER);

    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, NULL, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT);
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, &scheduler.tasks[1], &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_TASK_NOT_CURRENT);

    assert(nusantara_os_process_block(&manager, pid) == NUSANTARA_OS_PROCESS_OK);
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_PROCESS_NOT_RUNNING);

    assert(nusantara_os_process_resume(&manager, pid) == NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_running(&manager, pid) ==
           NUSANTARA_OS_PROCESS_INVALID_STATE);
    /* Resume changes BLOCKED -> READY; transition it through the process API. */
    manager.processes[0].state = NUSANTARA_OS_PROCESS_RUNNING;
    manager.processes[1] = manager.processes[0];
    manager.processes[1].pid = pid + 1u;
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_AMBIGUOUS_TASK);

    manager.processes[1].state = NUSANTARA_OS_PROCESS_UNUSED;
    manager.processes[0].page_table_root = 0u;
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_INVALID_ADDRESS_SPACE);
    return 0;
}
