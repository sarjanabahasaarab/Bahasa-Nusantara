/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "native-syscall-packet-slot.h"
int main(void) {
    nusantara_os_process_manager_t manager; nusantara_os_scheduler_t scheduler;
    nusantara_os_task_t *current = NULL; nus_x86_64_syscall_cpu_local_t state;
    nus_x86_64_gs_cpu_local_abi_t abi; nus_x86_64_syscall_result result;
    nus_x86_64_syscall_c_call_packet_t packet; nus_x86_64_syscall_packet_slot_t slot;
    nus_x86_64_syscall_c_adapter_status slot_adapter_status; uint64_t task_id=0u, pid=0u;
    assert(sizeof(packet)==136u); assert(offsetof(nus_x86_64_syscall_c_call_packet_t,abi)==32u);
    nusantara_os_process_manager_init(&manager); nusantara_os_scheduler_init(&scheduler);
    assert(nusantara_os_scheduler_add(&scheduler,(uintptr_t)0x8000u,NULL,5u,&task_id)==NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_process_create(&manager,0u,task_id,0x1000u,NUSANTARA_OS_PROCESS_USER,&pid)==NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_ready(&manager,pid)==NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_running(&manager,pid)==NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_scheduler_schedule(&scheduler,&current)==NUSANTARA_OS_SCHEDULER_OK);
    assert(current!=NULL && current->id==task_id);
    assert(nus_x86_64_syscall_cpu_local_init(&state,0u,UINT64_C(0xffff800000100000))==NUS_X86_64_SYSCALL_CPU_OK);
    assert(nus_x86_64_syscall_packet_slot_init(&slot)==NUS_X86_64_SYSCALL_PACKET_SLOT_OK);
    assert(nus_x86_64_gs_cpu_local_init(&abi,UINT64_C(0xffff800000100000),0u,&state)==NUS_X86_64_GS_CPU_LOCAL_OK);
    packet.magic=NUS_X86_64_SYSCALL_C_PACKET_MAGIC; packet.abi_version=NUS_X86_64_SYSCALL_C_PACKET_ABI_VERSION;
    packet.packet_size=sizeof(packet); packet.reserved=0u; packet.abi=&abi; packet.manager=&manager;
    packet.scheduler=&scheduler; packet.current_task=current; packet.copy_ops=NULL; packet.platform=NULL;
    packet.user_rsp=UINT64_C(0x700000); packet.user_rip=UINT64_C(0x401000); packet.user_rflags=UINT64_C(0x202);
    packet.syscall_number=NUS_X86_64_SYSCALL_PROCESS_ID; packet.argument1=0u; packet.argument2=0u; packet.out_result=&result;
    assert(nus_x86_64_syscall_packet_slot_dispatch(&slot,&packet,&slot_adapter_status)==NUS_X86_64_SYSCALL_PACKET_SLOT_OK);
    assert(slot_adapter_status==NUS_X86_64_SYSCALL_C_ADAPTER_OK && slot.phase==NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE && slot.generation==1u);
    assert(result.status==NUS_X86_64_SYSCALL_DISPATCH_OK && result.value==(int64_t)pid);
    assert(state.phase==NUS_X86_64_SYSCALL_CPU_RETURN_READY && state.return_value==(int64_t)pid);
    assert(nus_x86_64_syscall_cpu_local_retire(&state)==NUS_X86_64_SYSCALL_CPU_OK);
    packet.syscall_number=UINT64_C(0xffff);
    assert(nus_x86_64_syscall_packet_slot_dispatch(&slot,&packet,&slot_adapter_status)==NUS_X86_64_SYSCALL_PACKET_SLOT_OK);
    assert(slot_adapter_status==NUS_X86_64_SYSCALL_C_ADAPTER_OK && slot.generation==2u);
    assert(result.value==-38 && state.generation==2u);
    assert(nus_x86_64_syscall_cpu_local_retire(&state)==NUS_X86_64_SYSCALL_CPU_OK);
    /* Phase 836: rejected bridge preflight must not publish a partial result. */
    result.status=NUS_X86_64_SYSCALL_DISPATCH_INVALID_ARGUMENT;
    result.value=INT64_C(0x12345678);
    packet.user_rsp=0u;
    assert(nus_x86_64_syscall_c_adapter_dispatch(&packet)==NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE);
    assert(state.phase==NUS_X86_64_SYSCALL_CPU_IDLE && state.generation==2u);
    assert(result.status==NUS_X86_64_SYSCALL_DISPATCH_INVALID_ARGUMENT);
    assert(result.value==INT64_C(0x12345678));
    packet.user_rsp=UINT64_C(0x700000);
    packet.magic=0u; assert(nus_x86_64_syscall_c_adapter_dispatch(&packet)==NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT);
    packet.magic=NUS_X86_64_SYSCALL_C_PACKET_MAGIC; packet.abi_version=2u;
    assert(nus_x86_64_syscall_c_adapter_dispatch(&packet)==NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT);
    packet.abi_version=NUS_X86_64_SYSCALL_C_PACKET_ABI_VERSION; packet.packet_size=sizeof(packet)-8u;
    assert(nus_x86_64_syscall_c_adapter_dispatch(&packet)==NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT);
    packet.packet_size=sizeof(packet); packet.reserved=1u;
    assert(nus_x86_64_syscall_c_adapter_dispatch(&packet)==NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT);
    packet.reserved=0u; packet.out_result=NULL;
    assert(nus_x86_64_syscall_c_adapter_dispatch(&packet)==NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT);
    assert(nus_x86_64_syscall_c_adapter_dispatch(NULL)==NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT);
    return 0;
}
