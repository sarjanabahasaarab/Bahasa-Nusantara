/* SPDX-License-Identifier: Apache-2.0 */
#include "ring3-cpu-binding.h"
#include <stddef.h>
nus_x86_64_ring3_cpu_binding_status nus_x86_64_ring3_cpu_binding_prepare(
 const nus_x86_64_ring3_launch_packet *packet,
 const nus_x86_64_syscall_cpu_local_t *local,
 const nus_x86_64_gs_cpu_local_abi_t *gs,
 uint64_t expected_cpu_id,
 nus_x86_64_ring3_cpu_handoff_plan *out) {
 if(out==0)return NUS_X86_64_RING3_CPU_BINDING_INVALID_ARGUMENT;
 out->cpu_id=0u;out->pml4_physical=0u;out->kernel_stack_top=0u;
 out->user_frame=(nus_x86_64_user_iret_frame){0};out->prepared=0u;
 if(packet==0||local==0||gs==0)return NUS_X86_64_RING3_CPU_BINDING_INVALID_ARGUMENT;
 /* x86-64 paging structures can address at most physical bits 51:12.
  * The earlier launch preflight establishes the CPU-specific physical width;
  * this boundary also rejects impossible/truncated roots in a forged packet.
  */
 if(packet->validated==0u||packet->pml4_physical==0u||
    (packet->pml4_physical&UINT64_C(0xfff))!=0u||
    packet->pml4_physical>=UINT64_C(0x0010000000000000)||
    packet->kernel_stack_top<NUS_X86_64_SYSCALL_KERNEL_MIN||
    (packet->kernel_stack_top&UINT64_C(0xf))!=0u||
    packet->user_frame.rip<NUS_X86_64_SYSCALL_USER_MIN||
    packet->user_frame.rip>=NUS_X86_64_SYSCALL_USER_LIMIT||
    packet->user_frame.rsp<NUS_X86_64_SYSCALL_USER_MIN||
    packet->user_frame.rsp>=NUS_X86_64_SYSCALL_USER_LIMIT||
    packet->user_frame.cs!=NUS_X86_64_USER_CODE_SELECTOR||
    packet->user_frame.ss!=NUS_X86_64_USER_DATA_SELECTOR||
    packet->user_frame.rflags!=NUS_X86_64_USER_INITIAL_RFLAGS)
  return NUS_X86_64_RING3_CPU_BINDING_PACKET_INVALID;
 if(local->magic!=NUS_X86_64_SYSCALL_CPU_LOCAL_MAGIC||
    local->cpu_id!=expected_cpu_id)
  return NUS_X86_64_RING3_CPU_BINDING_CPU_MISMATCH;
 if(local->phase!=NUS_X86_64_SYSCALL_CPU_IDLE||
    local->current_task_id!=0u||local->current_process_id!=0u)
  return NUS_X86_64_RING3_CPU_BINDING_BUSY;
 if(local->kernel_stack_top!=packet->kernel_stack_top||
    gs->syscall_stack_top!=packet->kernel_stack_top)
  return NUS_X86_64_RING3_CPU_BINDING_STACK_MISMATCH;
 if(gs->cpu_id!=expected_cpu_id||gs->extended_state!=local||
    nus_x86_64_gs_cpu_local_validate(gs)!=NUS_X86_64_GS_CPU_LOCAL_OK)
  return NUS_X86_64_RING3_CPU_BINDING_GS_INVALID;
 out->cpu_id=expected_cpu_id;
 out->pml4_physical=packet->pml4_physical;
 out->kernel_stack_top=packet->kernel_stack_top;
 out->user_frame=packet->user_frame;
 out->prepared=1u;
 return NUS_X86_64_RING3_CPU_BINDING_OK;
}
