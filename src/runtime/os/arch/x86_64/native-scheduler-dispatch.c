/* SPDX-License-Identifier: Apache-2.0 */
#include "native-scheduler-dispatch.h"
nus_x86_64_dispatch_status nus_x86_64_scheduler_yield(
 nusantara_os_scheduler_t *scheduler,nus_x86_64_kernel_context *active_context,
 uint64_t *selected_task_id) {
 nusantara_os_task_t *next=0;
 nusantara_os_scheduler_status_t status;
 nus_x86_64_kernel_context *next_context;
 if(!selected_task_id)return NUS_X86_64_DISPATCH_INVALID_ARGUMENT;
 *selected_task_id=0u;
 if(!scheduler||!active_context)return NUS_X86_64_DISPATCH_INVALID_ARGUMENT;
 status=nusantara_os_scheduler_schedule(scheduler,&next);
 if(status==NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK)
  return NUS_X86_64_DISPATCH_NO_RUNNABLE_TASK;
 if(status!=NUSANTARA_OS_SCHEDULER_OK||!next)
  return NUS_X86_64_DISPATCH_INVALID_CONTEXT;
 next_context=(nus_x86_64_kernel_context *)next->architecture_context;
 if(!next_context||next_context->rsp==0u)
  return NUS_X86_64_DISPATCH_INVALID_CONTEXT;
 /* RSP changes whenever a context is suspended; refresh the scheduler mirror. */
 next->saved_stack_pointer=(uintptr_t)next_context->rsp;
 *selected_task_id=next->id;
 if(next_context!=active_context)
  nus_x86_64_context_switch(active_context,next_context);
 return NUS_X86_64_DISPATCH_OK;
}
