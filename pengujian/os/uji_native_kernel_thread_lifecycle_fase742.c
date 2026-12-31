/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-kernel-thread-lifecycle.h"
#include <assert.h>
#include <stdint.h>
static unsigned release_calls;
static int fail_once=1;
static int release_resources(void *context,void *stack,void *opaque) {
 assert(context==opaque);
 assert(stack!=0);
 ++release_calls;
 if(fail_once){fail_once=0;return -1;}
 return 0;
}
int main(void) {
 nusantara_os_scheduler_t scheduler;
 int context_one=1,context_two=2;
 uint64_t one=0u,two=0u;
 nusantara_os_task_t *next=0;
 unsigned char stack_one[4096],stack_two[4096];
 nusantara_os_scheduler_init(&scheduler);
 assert(nusantara_os_scheduler_add(&scheduler,0x1000u,&context_one,1u,&one)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&scheduler,0x2000u,&context_two,1u,&two)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&scheduler,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next&&next->id==one);
 assert(nus_x86_64_kernel_thread_terminate(&scheduler,one)==NUS_X86_64_THREAD_LIFECYCLE_OK);
 assert(nus_x86_64_kernel_thread_reap(&scheduler,one,&context_one,stack_one,
   release_resources,&context_one)==NUS_X86_64_THREAD_LIFECYCLE_SWITCH_NOT_ACKNOWLEDGED);
 assert(nusantara_os_scheduler_schedule(&scheduler,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next&&next->id==two);
 assert(nusantara_os_scheduler_acknowledge_switch(&scheduler,one)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nus_x86_64_kernel_thread_reap(&scheduler,one,&context_one,stack_one,
   release_resources,&context_one)==NUS_X86_64_THREAD_LIFECYCLE_RELEASE_FAILED);
 assert(nusantara_os_scheduler_find(&scheduler,one)!=0);
 assert(nus_x86_64_kernel_thread_reap(&scheduler,one,&context_one,stack_one,
   release_resources,&context_one)==NUS_X86_64_THREAD_LIFECYCLE_OK);
 assert(release_calls==2u);
 assert(nusantara_os_scheduler_find(&scheduler,one)==0);
 assert(nusantara_os_scheduler_find(&scheduler,two)!=0);
 assert(nus_x86_64_kernel_thread_reap(&scheduler,two,&context_two,stack_two,
   release_resources,&context_two)==NUS_X86_64_THREAD_LIFECYCLE_NOT_TERMINATED);
 assert(nus_x86_64_kernel_thread_terminate(&scheduler,two)==NUS_X86_64_THREAD_LIFECYCLE_OK);
 assert(nusantara_os_scheduler_schedule(&scheduler,&next)==NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK);
 assert(nusantara_os_scheduler_acknowledge_idle(&scheduler,two)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nus_x86_64_kernel_thread_reap(&scheduler,two,&context_two,stack_two,
   release_resources,&context_two)==NUS_X86_64_THREAD_LIFECYCLE_OK);
 return 0;
}
