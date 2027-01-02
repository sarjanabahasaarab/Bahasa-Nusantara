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
    uint64_t duplicate_pid = 0u;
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

    context.process_id = 999u;
    context.scheduler_task_id = 999u;
    context.pml4_physical = 0x9000u;
    context.process_kind = NUSANTARA_OS_PROCESS_KERNEL;
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, NULL, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT);
    assert(context.process_id == 0u && context.scheduler_task_id == 0u &&
           context.pml4_physical == 0u && context.process_kind == 0);
    context.process_id = 999u;
    context.scheduler_task_id = 999u;
    context.pml4_physical = 0x9000u;
    context.process_kind = NUSANTARA_OS_PROCESS_KERNEL;
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, &scheduler.tasks[1], &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_TASK_NOT_CURRENT);
    assert(context.process_id == 0u && context.scheduler_task_id == 0u &&
           context.pml4_physical == 0u && context.process_kind == 0);

    context.process_id = 999u;
    context.scheduler_task_id = 999u;
    context.pml4_physical = 0x9000u;
    context.process_kind = NUSANTARA_OS_PROCESS_KERNEL;
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, NULL, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT);
    assert(context.process_id == 0u && context.scheduler_task_id == 0u &&
           context.pml4_physical == 0u && context.process_kind == 0);

    context.process_id = 999u;
    context.scheduler_task_id = 999u;
    context.pml4_physical = 0x9000u;
    context.process_kind = NUSANTARA_OS_PROCESS_KERNEL;
    assert(nus_x86_64_resolve_syscall_process_context(
               NULL, &scheduler, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_INVALID_ARGUMENT);
    assert(context.process_id == 0u && context.scheduler_task_id == 0u &&
           context.pml4_physical == 0u && context.process_kind == 0);

    {
        nusantara_os_task_t detached = *task;
        detached.id = UINT64_C(0xabcdef);
        context.process_id = 999u;
        context.scheduler_task_id = 999u;
        context.pml4_physical = 0x9000u;
        context.process_kind = NUSANTARA_OS_PROCESS_KERNEL;
        assert(nus_x86_64_resolve_syscall_process_context(
                   &manager, &scheduler, &detached, &context) ==
               NUS_X86_64_SYSCALL_CONTEXT_TASK_NOT_CURRENT);
        assert(context.process_id == 0u && context.scheduler_task_id == 0u &&
               context.pml4_physical == 0u && context.process_kind == 0);
    }

    {
        nusantara_os_process_manager_t empty_manager;
        nusantara_os_process_manager_init(&empty_manager);
        context.process_id = 999u;
        context.scheduler_task_id = 999u;
        context.pml4_physical = 0x9000u;
        context.process_kind = NUSANTARA_OS_PROCESS_KERNEL;
        assert(nus_x86_64_resolve_syscall_process_context(
                   &empty_manager, &scheduler, task, &context) ==
               NUS_X86_64_SYSCALL_CONTEXT_PROCESS_NOT_FOUND);
        assert(context.process_id == 0u && context.scheduler_task_id == 0u &&
               context.pml4_physical == 0u && context.process_kind == 0);
    }

    assert(nusantara_os_process_block(&manager, pid) == NUSANTARA_OS_PROCESS_OK);
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_PROCESS_NOT_RUNNING);

    assert(nusantara_os_process_resume(&manager, pid) == NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_running(&manager, pid) == NUSANTARA_OS_PROCESS_OK);

    manager.processes[0].page_table_root = 0u;
    context.process_id = 999u;
    context.scheduler_task_id = 999u;
    context.pml4_physical = 0x9000u;
    context.process_kind = NUSANTARA_OS_PROCESS_KERNEL;
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_INVALID_ADDRESS_SPACE);
    assert(context.process_id == 0u && context.scheduler_task_id == 0u &&
           context.pml4_physical == 0u && context.process_kind == 0);
    manager.processes[0].page_table_root = 0x1000u;

    assert(nusantara_os_process_create(&manager, 0u, task_id, 0x2000u,
                                       NUSANTARA_OS_PROCESS_USER, &duplicate_pid) ==
           NUSANTARA_OS_PROCESS_OK);
    assert(duplicate_pid != pid);
    assert(nus_x86_64_resolve_syscall_process_context(
               &manager, &scheduler, task, &context) ==
           NUS_X86_64_SYSCALL_CONTEXT_AMBIGUOUS_TASK);
    return 0;
}
