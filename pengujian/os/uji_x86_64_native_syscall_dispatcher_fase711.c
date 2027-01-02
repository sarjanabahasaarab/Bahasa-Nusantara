/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-syscall-dispatcher.h"
#include "native-syscall-runtime-bridge.h"
#include "native-syscall-gs-dispatch-bridge.h"
typedef struct fixture {
 uint64_t pages[4][512],physical[4];
 char user[4096],output[4096];
 uint32_t output_length;
 uint64_t exited_pid;
 int32_t exit_code;
 unsigned locks,unlocks,exit_calls;
} fixture;
static int table_pointer(void *p,uint64_t physical,uint64_t **out) {
 fixture *f=p;unsigned i;for(i=0;i<4u;i++)if(f->physical[i]==physical){*out=f->pages[i];return 0;}return -1;
}
static int acquire(void *p){++((fixture*)p)->locks;return 0;}
static void release(void *p){++((fixture*)p)->unlocks;}
static int copy_from(void *p,void *d,uint64_t a,size_t n) {
 fixture*f=p;if(a<0x400000u||n>sizeof(f->user)||a-0x400000u>sizeof(f->user)-n)return -1;
 memcpy(d,f->user+(size_t)(a-0x400000u),n);return 0;
}
static int copy_to(void *p,uint64_t a,const void*s,size_t n) {
 fixture*f=p;if(a<0x400000u||n>sizeof(f->user)||a-0x400000u>sizeof(f->user)-n)return -1;
 memcpy(f->user+(size_t)(a-0x400000u),s,n);return 0;
}
static int console_write(void*p,const char*b,uint32_t n) {
 fixture*f=p;if(n>sizeof(f->output)-f->output_length)return -1;
 memcpy(f->output+f->output_length,b,n);f->output_length+=n;return 0;
}
static int request_exit(void*p,uint64_t pid,int32_t code) {
 fixture*f=p;f->exited_pid=pid;f->exit_code=code;++f->exit_calls;return 0;
}
int main(void) {
 fixture f={0};nusantara_os_process_manager_t manager;nusantara_os_scheduler_t scheduler;
 nusantara_os_task_t *task=NULL;nus_x86_64_paged_user_copy_ops copy={0};
 nus_x86_64_page_table_ops page_table={0};nus_x86_64_syscall_platform_ops platform={0};
 nus_x86_64_syscall_result r;nus_x86_64_syscall_cpu_local_t cpu_local,bridge_local,wrong_cpu_state;
 nus_x86_64_gs_cpu_local_abi_t gs_abi,wrong_cpu_abi;uint64_t pid=0u,task_id=0u;
 nus_x86_64_gs_dispatch_bridge_status bridge_status;
 nusantara_os_process_manager_init(&manager);nusantara_os_scheduler_init(&scheduler);
 assert(nusantara_os_scheduler_claim_owner(&scheduler,0u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&scheduler,0x8000u,NULL,5u,&task_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_process_create(&manager,0u,task_id,0x1000u,NUSANTARA_OS_PROCESS_USER,&pid)==NUSANTARA_OS_PROCESS_OK);
 assert(nusantara_os_process_mark_ready(&manager,pid)==NUSANTARA_OS_PROCESS_OK);
 assert(nusantara_os_process_mark_running(&manager,pid)==NUSANTARA_OS_PROCESS_OK);
 assert(nusantara_os_scheduler_schedule(&scheduler,&task)==NUSANTARA_OS_SCHEDULER_OK);
 f.physical[0]=0x1000u;f.physical[1]=0x2000u;f.physical[2]=0x3000u;f.physical[3]=0x4000u;
 f.pages[0][0]=0x2007u;f.pages[1][0]=0x3007u;f.pages[2][2]=0x4007u;f.pages[3][0]=0x5007u;
 memcpy(f.user,"NUSANTARA",9u);
 page_table.context=&f;page_table.table_pointer=table_pointer;
 copy.context=&f;copy.page_table=&page_table;copy.pml4_physical=0x1000u;copy.physical_address_bits=36u;
 copy.acquire_address_space=acquire;copy.release_address_space=release;
 copy.copy_from_user_fault_safe=copy_from;copy.copy_to_user_fault_safe=copy_to;
 platform.context=&f;platform.console_write=console_write;platform.request_process_exit=request_exit;
 assert(nus_x86_64_syscall_cpu_local_init(&cpu_local,0u,UINT64_C(0xffff800000010000))==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_syscall_cpu_local_begin(&cpu_local,task_id,pid,0x400ff0u,0x400100u,0x200u,2u,0u,0u)==NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
 assert(nus_x86_64_syscall_cpu_local_begin(&cpu_local,task_id,pid,0x400ff0u,0x400100u,0x202u|0x3000u,2u,0u,0u)==NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
 assert(nus_x86_64_syscall_cpu_local_begin(&cpu_local,task_id,pid,0x400ff0u,0x400100u,0x40202u,2u,0u,0u)==NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
 assert(nus_x86_64_syscall_cpu_local_begin(&cpu_local,task_id,pid,0x400ff0u,0x400100u,0x202u,2u,0u,0u)==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_syscall_dispatch_from_cpu_local(&cpu_local,&manager,&scheduler,task,&copy,&platform)==NUS_X86_64_SYSCALL_RUNTIME_OK);
 assert(cpu_local.phase==NUS_X86_64_SYSCALL_CPU_RETURN_READY&&cpu_local.return_value==(int64_t)pid);
 assert(nus_x86_64_syscall_cpu_local_retire(&cpu_local)==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_syscall_cpu_local_begin(&cpu_local,task_id,pid,0x400ff0u,0x400100u,0x202u,2u,0u,0u)==NUS_X86_64_SYSCALL_CPU_OK);
 cpu_local.cpu_id=1u;
 assert(nus_x86_64_syscall_dispatch_from_cpu_local(&cpu_local,&manager,&scheduler,task,&copy,&platform)==NUS_X86_64_SYSCALL_RUNTIME_INVALID_CPU_STATE);
 assert(cpu_local.phase==NUS_X86_64_SYSCALL_CPU_IN_SYSCALL);
 cpu_local.cpu_id=0u;
 assert(nus_x86_64_syscall_dispatch_from_cpu_local(&cpu_local,&manager,&scheduler,task,&copy,&platform)==NUS_X86_64_SYSCALL_RUNTIME_OK);
 assert(cpu_local.phase==NUS_X86_64_SYSCALL_CPU_RETURN_READY&&cpu_local.return_value==(int64_t)pid);
 assert(nus_x86_64_syscall_cpu_local_retire(&cpu_local)==NUS_X86_64_SYSCALL_CPU_OK);
 r=nus_x86_64_dispatch_syscall(&manager,&scheduler,task,&copy,&platform,2u,0u,0u);
 assert(r.status==NUS_X86_64_SYSCALL_DISPATCH_OK&&r.value==(int64_t)pid);
 r=nus_x86_64_dispatch_syscall(&manager,&scheduler,task,&copy,&platform,6u,0x400000u,9u);
 assert(r.status==NUS_X86_64_SYSCALL_DISPATCH_OK&&r.value==9);
 assert(f.output_length==9u&&memcmp(f.output,"NUSANTARA",9u)==0);
 r=nus_x86_64_dispatch_syscall(&manager,&scheduler,task,&copy,&platform,6u,0x700000u,9u);
 assert(r.status==NUS_X86_64_SYSCALL_DISPATCH_COPY_FAILURE&&r.value==-14);
 assert(nus_x86_64_syscall_cpu_local_begin(&cpu_local,task_id,pid,0x400ff0u,0x400100u,0x202u,1u,7u,0u)==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_syscall_dispatch_from_cpu_local(&cpu_local,&manager,&scheduler,task,&copy,&platform)==NUS_X86_64_SYSCALL_RUNTIME_EXIT_HANDOFF_RETURNED);
 assert(cpu_local.phase==NUS_X86_64_SYSCALL_CPU_IN_SYSCALL);
 r=nus_x86_64_dispatch_syscall(&manager,&scheduler,task,&copy,&platform,1u,7u,0u);
 assert(r.status==NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED);
 assert(f.exit_calls==2u&&f.exited_pid==pid&&f.exit_code==7);
 r=nus_x86_64_dispatch_syscall(&manager,&scheduler,task,&copy,&platform,0xffffu,0u,0u);
 assert(r.status==NUS_X86_64_SYSCALL_DISPATCH_OK&&r.value==-38);
 assert(f.locks==f.unlocks);
 /* Exercise the GS bridge exit-failure path, not only the lower-level runtime
  * bridge: a returning exit callback must leave the per-CPU slot fail-stopped.
  */
 assert(nus_x86_64_syscall_cpu_local_init(&bridge_local,0u,
  UINT64_C(0xffff800000010000))==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_gs_cpu_local_init(&gs_abi,
  UINT64_C(0xffff800000010000),0u,&bridge_local)==NUS_X86_64_GS_CPU_LOCAL_OK);
 bridge_status=nus_x86_64_syscall_gs_dispatch_bridge(&gs_abi,&manager,&scheduler,
  task,&copy,&platform,0x400ff0u,0x400100u,0x202u,1u,9u,0u,&r);
 assert(bridge_status==NUS_X86_64_GS_BRIDGE_EXIT_HANDOFF_RETURNED);
 assert(r.status==NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED);
 assert(bridge_local.phase==NUS_X86_64_SYSCALL_CPU_IN_SYSCALL);
 assert(bridge_local.current_task_id==task_id&&bridge_local.current_process_id==pid);
 assert(f.exit_calls==3u);
 /* A valid CPU-1 GS block must not dispatch through a scheduler claimed by CPU 0. */
 assert(nus_x86_64_syscall_cpu_local_init(&wrong_cpu_state,1u,
  UINT64_C(0xffff800000020000))==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_gs_cpu_local_init(&wrong_cpu_abi,
  UINT64_C(0xffff800000020000),1u,&wrong_cpu_state)==NUS_X86_64_GS_CPU_LOCAL_OK);
 bridge_status=nus_x86_64_syscall_gs_dispatch_bridge(&wrong_cpu_abi,&manager,&scheduler,
  task,&copy,&platform,0x400ff0u,0x400100u,0x202u,2u,0u,0u,&r);
 assert(bridge_status==NUS_X86_64_GS_BRIDGE_CPU_OWNERSHIP_MISMATCH);
 assert(wrong_cpu_state.phase==NUS_X86_64_SYSCALL_CPU_IDLE);
 assert(wrong_cpu_state.generation==0u);
 assert(f.exit_calls==3u);
 return 0;
}
