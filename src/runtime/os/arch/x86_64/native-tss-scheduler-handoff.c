/* SPDX-License-Identifier: Apache-2.0 */
#include "native-tss-scheduler-handoff.h"
static int valid_kernel_stack_top(uint64_t p) {
 /* NUSANTARA currently uses the canonical upper 48-bit kernel address half. */
 return p >= UINT64_C(0xffff800000000000) && (p & UINT64_C(15)) == 0u;
}
nus_x86_64_tss_handoff_status nus_x86_64_scheduler_yield_with_tss(
 nusantara_os_scheduler_t *scheduler,nus_x86_64_kernel_context *active_context,
 nus_x86_64_resolve_kernel_stack_top_fn resolve_stack_top,void *resolver_context,
 nus_x86_64_install_rsp0_fn install_rsp0,void *tss_context,
 uint64_t *selected_task_id) {
 nusantara_os_task_t *next=0;
 nusantara_os_scheduler_status_t status;
 nus_x86_64_kernel_context *next_context;
 uint64_t stack_top=0u;
 if(!selected_task_id)return NUS_X86_64_TSS_HANDOFF_INVALID_ARGUMENT;
 *selected_task_id=0u;
 if(!scheduler||!active_context||!resolve_stack_top||!install_rsp0)
  return NUS_X86_64_TSS_HANDOFF_INVALID_ARGUMENT;
 status=nusantara_os_scheduler_schedule(scheduler,&next);
 if(status==NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK)
  return NUS_X86_64_TSS_HANDOFF_NO_RUNNABLE_TASK;
 if(status!=NUSANTARA_OS_SCHEDULER_OK||!next)
  return NUS_X86_64_TSS_HANDOFF_INVALID_CONTEXT;
 next_context=(nus_x86_64_kernel_context *)next->architecture_context;
 if(!next_context||next_context->rsp==0u)
  return NUS_X86_64_TSS_HANDOFF_INVALID_CONTEXT;
 if(resolve_stack_top(next->architecture_context,&stack_top,resolver_context)!=0||
    !valid_kernel_stack_top(stack_top))
  return NUS_X86_64_TSS_HANDOFF_STACK_RESOLUTION_FAILED;
 if(install_rsp0(stack_top,tss_context)!=0)
  return NUS_X86_64_TSS_HANDOFF_TSS_UPDATE_FAILED;
 next->saved_stack_pointer=(uintptr_t)next_context->rsp;
 *selected_task_id=next->id;
 if(next_context!=active_context)
  nus_x86_64_context_switch(active_context,next_context);
 return NUS_X86_64_TSS_HANDOFF_OK;
}
