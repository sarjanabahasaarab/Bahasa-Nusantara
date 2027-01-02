/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-runtime-bridge.h"
#include "native-syscall-process-context.h"
nus_x86_64_syscall_runtime_status nus_x86_64_syscall_dispatch_from_cpu_local(
 nus_x86_64_syscall_cpu_local_t *local,
 const nusantara_os_process_manager_t *manager,
 const nusantara_os_scheduler_t *scheduler,
 const nusantara_os_task_t *task,
 const nus_x86_64_paged_user_copy_ops *copy_ops,
 const nus_x86_64_syscall_platform_ops *platform) {
 nus_x86_64_syscall_process_context process;
 nus_x86_64_syscall_result result;
 if(!local||!manager||!scheduler||!task)
  return NUS_X86_64_SYSCALL_RUNTIME_INVALID_ARGUMENT;
 if(local->magic!=NUS_X86_64_SYSCALL_CPU_LOCAL_MAGIC||
    local->phase!=NUS_X86_64_SYSCALL_CPU_IN_SYSCALL||
    local->cpu_id>UINT32_MAX||
    !nusantara_os_scheduler_owner_matches(scheduler,(uint32_t)local->cpu_id))
  return NUS_X86_64_SYSCALL_RUNTIME_INVALID_CPU_STATE;
 if(nus_x86_64_resolve_syscall_process_context(manager,scheduler,task,&process)!=
    NUS_X86_64_SYSCALL_CONTEXT_OK||
    local->current_task_id!=task->id||
    local->current_process_id!=process.process_id)
  return NUS_X86_64_SYSCALL_RUNTIME_CONTEXT_MISMATCH;
 result=nus_x86_64_dispatch_syscall(manager,scheduler,task,copy_ops,platform,
    local->syscall_number,local->argument1,local->argument2);
 if(result.status==NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED)
  return NUS_X86_64_SYSCALL_RUNTIME_EXIT_HANDOFF_RETURNED;
 if(nus_x86_64_syscall_cpu_local_finish(local,result.value)!=NUS_X86_64_SYSCALL_CPU_OK)
  return NUS_X86_64_SYSCALL_RUNTIME_INVALID_CPU_STATE;
 return NUS_X86_64_SYSCALL_RUNTIME_OK;
}
