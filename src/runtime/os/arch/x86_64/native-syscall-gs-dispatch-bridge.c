/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-gs-dispatch-bridge.h"

nus_x86_64_gs_dispatch_bridge_status nus_x86_64_syscall_gs_dispatch_bridge(
 const nus_x86_64_gs_cpu_local_abi_t *abi,
 const nusantara_os_process_manager_t *manager,
 const nusantara_os_scheduler_t *scheduler,
 const nusantara_os_task_t *current_task,
 const nus_x86_64_paged_user_copy_ops *copy_ops,
 const nus_x86_64_syscall_platform_ops *platform,
 uint64_t user_rsp,uint64_t user_rip,uint64_t user_rflags,
 uint64_t number,uint64_t arg1,uint64_t arg2,
 nus_x86_64_syscall_result *out_result) {
 nus_x86_64_syscall_process_context process;
 nus_x86_64_syscall_cpu_local_t *state;
 nus_x86_64_syscall_context_status context_status;
 nus_x86_64_syscall_cpu_status state_status;
 if(abi==NULL||manager==NULL||scheduler==NULL||current_task==NULL||out_result==NULL)
  return NUS_X86_64_GS_BRIDGE_INVALID_ARGUMENT;
 if(nus_x86_64_gs_cpu_local_validate(abi)!=NUS_X86_64_GS_CPU_LOCAL_OK)
  return NUS_X86_64_GS_BRIDGE_INVALID_CPU_LOCAL;
 /* A claimed scheduler is owned by one logical CPU. Do not let a valid
  * per-CPU GS block dispatch against that scheduler from another CPU. */
 if(nusantara_os_scheduler_owner_claimed(scheduler) &&
    (abi->cpu_id>UINT32_MAX ||
     !nusantara_os_scheduler_owner_matches(scheduler,(uint32_t)abi->cpu_id)))
  return NUS_X86_64_GS_BRIDGE_CPU_OWNERSHIP_MISMATCH;
 if(current_task->id==0u||abi->extended_state->phase!=NUS_X86_64_SYSCALL_CPU_IDLE)
  return NUS_X86_64_GS_BRIDGE_STATE_FAILURE;
 context_status=nus_x86_64_resolve_syscall_process_context(
  manager,scheduler,current_task,&process);
 if(context_status!=NUS_X86_64_SYSCALL_CONTEXT_OK)
  return NUS_X86_64_GS_BRIDGE_CONTEXT_FAILURE;
 state=abi->extended_state;
 state_status=nus_x86_64_syscall_cpu_local_begin(state,current_task->id,
  process.process_id,user_rsp,user_rip,user_rflags,number,arg1,arg2);
 if(state_status!=NUS_X86_64_SYSCALL_CPU_OK)
  return NUS_X86_64_GS_BRIDGE_STATE_FAILURE;
 *out_result=nus_x86_64_dispatch_syscall(manager,scheduler,current_task,
  copy_ops,platform,number,arg1,arg2);
 /* A successful process-exit request is required to transfer control away
  * without returning. If the platform callback returns, keep the CPU-local
  * state in IN_SYSCALL: publishing RETURN_READY would permit user-mode
  * execution to resume after a failed exit handoff.
  */
 if(out_result->status==NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED)
  return NUS_X86_64_GS_BRIDGE_EXIT_HANDOFF_RETURNED;
 state_status=nus_x86_64_syscall_cpu_local_finish(state,out_result->value);
 if(state_status!=NUS_X86_64_SYSCALL_CPU_OK)
  return NUS_X86_64_GS_BRIDGE_STATE_FAILURE;
 return NUS_X86_64_GS_BRIDGE_OK;
}
