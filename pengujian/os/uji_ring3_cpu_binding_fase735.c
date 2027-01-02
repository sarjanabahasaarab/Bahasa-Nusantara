/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/ring3-cpu-binding.h"
#include <assert.h>
#include <stdint.h>
int main(void) {
 nus_x86_64_ring3_launch_packet packet={0};
 nus_x86_64_syscall_cpu_local_t local={0};
 nus_x86_64_gs_cpu_local_abi_t gs={0};
 nus_x86_64_ring3_cpu_handoff_plan plan={0};
 const uint64_t stack=UINT64_C(0xffff900000102000);
 packet.validated=1u;packet.pml4_physical=UINT64_C(0x1000);
 packet.kernel_stack_top=stack;
 packet.user_frame.rip=UINT64_C(0x400000);
 packet.user_frame.cs=NUS_X86_64_USER_CODE_SELECTOR;
 packet.user_frame.rflags=NUS_X86_64_USER_INITIAL_RFLAGS;
 packet.user_frame.rsp=UINT64_C(0x70001ff8);
 packet.user_frame.ss=NUS_X86_64_USER_DATA_SELECTOR;
 assert(nus_x86_64_syscall_cpu_local_init(&local,3u,stack)==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_gs_cpu_local_init(&gs,stack,3u,&local)==NUS_X86_64_GS_CPU_LOCAL_OK);
 assert(nus_x86_64_ring3_cpu_binding_prepare(&packet,&local,&gs,3u,&plan)==NUS_X86_64_RING3_CPU_BINDING_OK);
 assert(plan.prepared==1u&&plan.cpu_id==3u&&plan.pml4_physical==0x1000u);
 assert(plan.kernel_stack_top==stack&&plan.user_frame.rip==packet.user_frame.rip);

 /* Reject impossible physical roots before publishing a handoff plan. */
 packet.pml4_physical=UINT64_C(0x0010000000000000);
 assert(nus_x86_64_ring3_cpu_binding_prepare(&packet,&local,&gs,3u,&plan)==NUS_X86_64_RING3_CPU_BINDING_PACKET_INVALID);
 assert(plan.prepared==0u&&plan.pml4_physical==0u);
 packet.pml4_physical=UINT64_C(0x1000);

 packet.validated=0u;
 assert(nus_x86_64_ring3_cpu_binding_prepare(&packet,&local,&gs,3u,&plan)==NUS_X86_64_RING3_CPU_BINDING_PACKET_INVALID);
 assert(plan.prepared==0u);
 packet.validated=1u;
 assert(nus_x86_64_ring3_cpu_binding_prepare(&packet,&local,&gs,4u,&plan)==NUS_X86_64_RING3_CPU_BINDING_CPU_MISMATCH);
 assert(nus_x86_64_syscall_cpu_local_begin(&local,9u,11u,0x70001000u,0x400000u,0x202u,1u,0u,0u)==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_ring3_cpu_binding_prepare(&packet,&local,&gs,3u,&plan)==NUS_X86_64_RING3_CPU_BINDING_BUSY);
 assert(nus_x86_64_syscall_cpu_local_finish(&local,0)==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_syscall_cpu_local_retire(&local)==NUS_X86_64_SYSCALL_CPU_OK);
 gs.syscall_stack_top=stack+16u;
 assert(nus_x86_64_ring3_cpu_binding_prepare(&packet,&local,&gs,3u,&plan)==NUS_X86_64_RING3_CPU_BINDING_STACK_MISMATCH);
 gs.syscall_stack_top=stack;gs.cpu_id=4u;
 assert(nus_x86_64_ring3_cpu_binding_prepare(&packet,&local,&gs,3u,&plan)==NUS_X86_64_RING3_CPU_BINDING_GS_INVALID);
 return 0;
}
