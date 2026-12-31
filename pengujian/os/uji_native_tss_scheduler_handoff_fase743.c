/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-tss-scheduler-handoff.h"
#include "../../src/runtime/os/arch/x86_64/native-kernel-thread.h"
#include <assert.h>
#include <stdint.h>
static nusantara_os_scheduler_t scheduler;
static nus_x86_64_kernel_context boot_context,worker_context;
static unsigned char worker_stack[8192] __attribute__((aligned(16)));
static uint64_t installed_rsp0;
static unsigned install_count;
static int fail_install;
static uint64_t worker_stack_top;
static int resolve_stack(void *context,uint64_t *top,void *opaque) {
 if(context!=opaque||!top)return -1;
 *top=worker_stack_top;return 0;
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
   resolve_stack,&worker_context,install_rsp0,0,&(uint64_t){0})==NUS_X86_64_TSS_HANDOFF_OK);
}
int main(void) {
 uint64_t boot_id=0u,worker_id=0u,selected=0u;
 nusantara_os_task_t *task=0;
 nusantara_os_scheduler_init(&scheduler);
 boot_context.rsp=1u;
 worker_stack_top=((uint64_t)(uintptr_t)worker_stack+sizeof worker_stack)&~UINT64_C(15);
 assert(nusantara_os_scheduler_add(&scheduler,(uintptr_t)boot_context.rsp,&boot_context,1u,&boot_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nus_x86_64_scheduler_add_kernel_thread(&scheduler,&worker_context,
   worker_stack,sizeof worker_stack,worker,worker_exit,1u,&worker_id)==NUS_X86_64_KERNEL_THREAD_OK);
 /* Selection of bootstrap is a no-op but must install its RSP0. */
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,&boot_context,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_OK);
 assert(selected==boot_id&&install_count==1u);
 assert(installed_rsp0==worker_stack_top); /* Resolver is intentionally checked below. */
 fail_install=1;
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,&boot_context,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_TSS_UPDATE_FAILED);
 fail_install=0;
 assert(nus_x86_64_scheduler_yield_with_tss(&scheduler,&boot_context,
   resolve_stack,&boot_context,install_rsp0,0,&selected)==NUS_X86_64_TSS_HANDOFF_OK);
 assert(selected==worker_id);
 assert(nusantara_os_scheduler_schedule(&scheduler,&task)==NUSANTARA_OS_SCHEDULER_OK);
 assert(task!=0);
 return 0;
}
