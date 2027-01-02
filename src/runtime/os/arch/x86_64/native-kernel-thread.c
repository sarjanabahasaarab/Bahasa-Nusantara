/* SPDX-License-Identifier: Apache-2.0 */
#include "native-kernel-thread.h"
#include <stdint.h>
nus_x86_64_kernel_thread_status nus_x86_64_kernel_context_init(
 nus_x86_64_kernel_context *context,void *stack_base,size_t stack_bytes,
 void (*entry)(void),void (*exit_trampoline)(void)) {
 uintptr_t base,top,aligned_top,initial_sp;
 uint64_t *slots;
 if(context==0||stack_base==0||entry==0||exit_trampoline==0)
  return NUS_X86_64_KERNEL_THREAD_INVALID_ARGUMENT;
 *context=(nus_x86_64_kernel_context){0};
 base=(uintptr_t)stack_base;
 if(stack_bytes>UINTPTR_MAX-base)return NUS_X86_64_KERNEL_THREAD_STACK_OVERFLOW;
 if(stack_bytes<256u)return NUS_X86_64_KERNEL_THREAD_STACK_TOO_SMALL;
 top=base+stack_bytes;
 aligned_top=top&~(uintptr_t)15u;
 if(aligned_top<base||aligned_top-base<16u)
  return NUS_X86_64_KERNEL_THREAD_STACK_TOO_SMALL;
 initial_sp=aligned_top-16u;
 if(initial_sp<base||aligned_top-initial_sp!=16u)
  return NUS_X86_64_KERNEL_THREAD_STACK_TOO_SMALL;
 slots=(uint64_t *)initial_sp;
 slots[0]=(uint64_t)(uintptr_t)entry;
 slots[1]=(uint64_t)(uintptr_t)exit_trampoline;
 context->rsp=(uint64_t)initial_sp;
 return NUS_X86_64_KERNEL_THREAD_OK;
}
nus_x86_64_kernel_thread_status nus_x86_64_scheduler_add_kernel_thread(
 nusantara_os_scheduler_t *scheduler,nus_x86_64_kernel_context *context,
 void *stack_base,size_t stack_bytes,void (*entry)(void),
 void (*exit_trampoline)(void),uint32_t quantum,uint64_t *task_id) {
 nus_x86_64_kernel_thread_status status;
 nusantara_os_scheduler_status_t sched_status;
 if(scheduler==0||context==0||task_id==0)
  return NUS_X86_64_KERNEL_THREAD_INVALID_ARGUMENT;
 status=nus_x86_64_kernel_context_init(context,stack_base,stack_bytes,entry,exit_trampoline);
 if(status!=NUS_X86_64_KERNEL_THREAD_OK)return status;
 sched_status=nusantara_os_scheduler_add(scheduler,(uintptr_t)context->rsp,context,quantum,task_id);
 if(sched_status!=NUSANTARA_OS_SCHEDULER_OK) {
  *context=(nus_x86_64_kernel_context){0};
  return NUS_X86_64_KERNEL_THREAD_SCHEDULER_FAILURE;
 }
 return NUS_X86_64_KERNEL_THREAD_OK;
}
