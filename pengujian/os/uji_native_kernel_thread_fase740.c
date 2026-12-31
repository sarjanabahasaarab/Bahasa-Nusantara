/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-kernel-thread.h"
#include <assert.h>
#include <stdint.h>
static nus_x86_64_kernel_context contexts[2];
static unsigned char stacks[2][4096] __attribute__((aligned(16)));
static void thread_one(void) {}
static void thread_two(void) {}
static void thread_exit(void) { for(;;) { } }
int main(void) {
 nusantara_os_scheduler_t scheduler;
 uint64_t first=0u,second=0u,selected=0u;
 nusantara_os_task_t *task=0;
 uint64_t *words;
 nusantara_os_scheduler_init(&scheduler);
 assert(nus_x86_64_kernel_context_init(&contexts[0],stacks[0],sizeof stacks[0],thread_one,thread_exit)==NUS_X86_64_KERNEL_THREAD_OK);
 assert(contexts[0].rsp!=0u&&(contexts[0].rsp&15u)==0u);
 words=(uint64_t *)(uintptr_t)contexts[0].rsp;
 assert(words[0]==(uint64_t)(uintptr_t)thread_one);
 assert(words[1]==(uint64_t)(uintptr_t)thread_exit);
 assert(nus_x86_64_kernel_context_init(&contexts[1],stacks[1],sizeof stacks[1],thread_two,thread_exit)==NUS_X86_64_KERNEL_THREAD_OK);
 assert(nus_x86_64_scheduler_add_kernel_thread(&scheduler,&contexts[0],stacks[0],sizeof stacks[0],thread_one,thread_exit,3u,&first)==NUS_X86_64_KERNEL_THREAD_OK);
 assert(nus_x86_64_scheduler_add_kernel_thread(&scheduler,&contexts[1],stacks[1],sizeof stacks[1],thread_two,thread_exit,4u,&second)==NUS_X86_64_KERNEL_THREAD_OK);
 assert(first!=0u&&second!=0u&&first!=second);
 assert(nusantara_os_scheduler_schedule(&scheduler,&task)==NUSANTARA_OS_SCHEDULER_OK);
 assert(task!=0&&task->id==first&&task->architecture_context==&contexts[0]);
 assert(task->saved_stack_pointer==contexts[0].rsp);
 assert(nusantara_os_scheduler_schedule(&scheduler,&task)==NUSANTARA_OS_SCHEDULER_OK);
 assert(task!=0&&task->id==second&&task->architecture_context==&contexts[1]);
 assert(task->saved_stack_pointer==contexts[1].rsp);
 assert(nus_x86_64_kernel_context_init(&contexts[0],stacks[0],32u,thread_one,thread_exit)==NUS_X86_64_KERNEL_THREAD_STACK_TOO_SMALL);
 assert(contexts[0].rsp==0u);
 assert(nus_x86_64_kernel_context_init(&contexts[0],stacks[0],sizeof stacks[0],0,thread_exit)==NUS_X86_64_KERNEL_THREAD_INVALID_ARGUMENT);
 assert(contexts[0].rsp==0u);
 assert(nus_x86_64_kernel_context_init(&contexts[0],(void *)(UINTPTR_MAX-7u),16u,thread_one,thread_exit)==NUS_X86_64_KERNEL_THREAD_STACK_OVERFLOW);
 assert(nus_x86_64_scheduler_add_kernel_thread(&scheduler,&contexts[0],stacks[0],sizeof stacks[0],thread_one,thread_exit,1u,&selected)==NUS_X86_64_KERNEL_THREAD_OK);
 assert(selected!=first&&selected!=second);
 return 0;
}
