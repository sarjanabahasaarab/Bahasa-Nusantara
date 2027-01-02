/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-scheduler-dispatch.h"
#include "../../src/runtime/os/arch/x86_64/native-kernel-thread.h"
#include <assert.h>
#include <stdint.h>
static nusantara_os_scheduler_t scheduler;
static nus_x86_64_kernel_context boot_context,worker_one_context,worker_two_context;
static unsigned char worker_one_stack[8192] __attribute__((aligned(16)));
static unsigned char worker_two_stack[8192] __attribute__((aligned(16)));
static volatile unsigned stage;
static uint64_t selected,one_id,two_id;
static void thread_exit(void) { for(;;) { } }
static void worker_one(void) {
 stage=1u;
 assert(nus_x86_64_scheduler_yield(&scheduler,&worker_one_context,&selected)==NUS_X86_64_DISPATCH_OK);
 stage=3u;
 assert(nus_x86_64_scheduler_yield(&scheduler,&worker_one_context,&selected)==NUS_X86_64_DISPATCH_OK);
 stage=5u;
 assert(nusantara_os_scheduler_block(&scheduler,one_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nus_x86_64_scheduler_yield(&scheduler,&worker_one_context,&selected)==NUS_X86_64_DISPATCH_OK);
 for(;;) { }
}
static void worker_two(void) {
 stage=2u;
 assert(nus_x86_64_scheduler_yield(&scheduler,&worker_two_context,&selected)==NUS_X86_64_DISPATCH_OK);
 stage=4u;
 assert(nus_x86_64_scheduler_yield(&scheduler,&worker_two_context,&selected)==NUS_X86_64_DISPATCH_OK);
 stage=6u;
 assert(nusantara_os_scheduler_block(&scheduler,two_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nus_x86_64_scheduler_yield(&scheduler,&worker_two_context,&selected)==NUS_X86_64_DISPATCH_OK);
 for(;;) { }
}
int main(void) {
 uint64_t boot_id=0u;
 nusantara_os_scheduler_init(&scheduler);
 selected=UINT64_MAX;
 assert(nus_x86_64_scheduler_yield(&scheduler,&boot_context,&selected)==NUS_X86_64_DISPATCH_NO_RUNNABLE_TASK);
 assert(selected==0u);
 boot_context.rsp=1u; /* active bootstrap context; saved by the first real switch */
 /* Register the already-running bootstrap stack as the first schedulable context. */
 assert(nusantara_os_scheduler_add(&scheduler,1u,&boot_context,1u,&boot_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nus_x86_64_scheduler_add_kernel_thread(&scheduler,&worker_one_context,
   worker_one_stack,sizeof worker_one_stack,worker_one,thread_exit,1u,&one_id)==NUS_X86_64_KERNEL_THREAD_OK);
 assert(nus_x86_64_scheduler_add_kernel_thread(&scheduler,&worker_two_context,
   worker_two_stack,sizeof worker_two_stack,worker_two,thread_exit,1u,&two_id)==NUS_X86_64_KERNEL_THREAD_OK);
 /* First selection is the currently executing bootstrap context: no switch. */
 assert(nus_x86_64_scheduler_yield(&scheduler,&boot_context,&selected)==NUS_X86_64_DISPATCH_OK);
 assert(selected==boot_id&&stage==0u);
 /* Select worker one; it yields to worker two, which yields back to bootstrap. */
 assert(nus_x86_64_scheduler_yield(&scheduler,&boot_context,&selected)==NUS_X86_64_DISPATCH_OK);
 assert(selected==boot_id||selected==one_id||selected==two_id);
 assert(stage==2u);
 assert(nus_x86_64_scheduler_yield(&scheduler,&boot_context,&selected)==NUS_X86_64_DISPATCH_OK);
 assert(stage==4u);
 assert(nus_x86_64_scheduler_yield(&scheduler,&boot_context,&selected)==NUS_X86_64_DISPATCH_OK);
 assert(stage==6u);
 return 0;
}
