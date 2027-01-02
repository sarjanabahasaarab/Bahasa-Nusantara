/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-tss-scheduler-handoff.h"
#include "../../src/runtime/os/arch/x86_64/native-kernel-thread.h"
#include <assert.h>
#include <stdint.h>
static nusantara_os_scheduler_t scheduler;
static nus_x86_64_kernel_context boot_context,worker_context;
static unsigned char worker_stack[8192] __attribute__((aligned(16)));
static uint64_t installed_rsp0,boot_stack_top,worker_stack_top;
static unsigned install_count;
static int fail_install,invalid_stack;
static uint64_t selected;
static int resolve_stack(void *context,uint64_t *top,void *opaque) {
 (void)opaque;
 if(!context||!top)return -1;
 if(context==&boot_context)*top=invalid_stack?UINT64_C(0x70000000):boot_stack_top;
 else if(context==&worker_context)*top=worker_stack_top;
 else return -1;
 return 0;
}
static int install_rsp0(uint64_t top,void *opaque) {
 (void)opaque;
 if(fail_install)return -1;
 installed_rsp0=top;++install_count;return 0;
}
static void worker_exit(void) { for(;;){} }
static void worker(void) {
 assert(installed_rsp0==worker_stack_top);
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&worker_context,
   resolve_stack,0,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_OK);
 assert(installed_rsp0==boot_stack_top);
}
int main(void) {
 uint64_t boot_id=0u,worker_id=0u,previous_rsp0;
 unsigned previous_install_count;
 nusantara_os_scheduler_init(&scheduler);
 selected=UINT64_MAX;
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,0,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_NO_RUNNABLE_TASK);
 assert(selected==0u&&install_count==0u);
 boot_context.rsp=1u;
 boot_stack_top=UINT64_C(0xffff800000010000);
 /* Test the kernel virtual stack-top contract independently of host storage. */
 worker_stack_top=UINT64_C(0xffff800000020000);
 assert(nusantara_os_scheduler_add(&scheduler,(uintptr_t)boot_context.rsp,&boot_context,1u,&boot_id)==NUSANTARA_OS_SCHEDULER_OK);
 invalid_stack=1;
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,0,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_STACK_RESOLUTION_FAILED);
 assert(install_count==0u);
 invalid_stack=0;
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,0,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_OK);
 assert(selected==boot_id&&install_count==1u&&installed_rsp0==boot_stack_top);
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,0,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_OK);
 assert(selected==boot_id&&installed_rsp0==boot_stack_top&&install_count==2u);
 assert(nus_x86_64_scheduler_add_kernel_thread(&scheduler,&worker_context,
   worker_stack,sizeof worker_stack,worker,worker_exit,1u,&worker_id)==NUS_X86_64_KERNEL_THREAD_OK);
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,0,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_OK);
 /* The scheduler can select either runnable task; selected RSP0 is always valid. */
 assert(installed_rsp0==boot_stack_top||installed_rsp0==worker_stack_top);
 previous_rsp0=installed_rsp0;
 previous_install_count=install_count;
 selected=UINT64_MAX;
 fail_install=1;
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,0,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_TSS_UPDATE_FAILED);
 /* Failure must not publish a selected task or report a successful callback. */
 assert(selected==UINT64_MAX);
 assert(installed_rsp0==previous_rsp0&&install_count==previous_install_count);
 (void)worker_id;
 return 0;
}
