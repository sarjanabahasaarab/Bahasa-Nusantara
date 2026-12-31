/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-c-adapter.h"
nus_x86_64_syscall_c_adapter_status nus_x86_64_syscall_c_adapter_dispatch(
    const nus_x86_64_syscall_c_call_packet_t *packet) {
    nus_x86_64_gs_dispatch_bridge_status status;
    if (packet == NULL || ((uintptr_t)packet & (uintptr_t)7u) != 0u ||
        packet->magic != NUS_X86_64_SYSCALL_C_PACKET_MAGIC ||
        packet->abi_version != NUS_X86_64_SYSCALL_C_PACKET_ABI_VERSION ||
        packet->packet_size != (uint64_t)sizeof(*packet) || packet->reserved != 0u ||
        packet->abi == NULL || packet->manager == NULL || packet->scheduler == NULL ||
        packet->current_task == NULL || packet->out_result == NULL) {
        return NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT;
    }
    status = nus_x86_64_syscall_gs_dispatch_bridge(
        packet->abi, packet->manager, packet->scheduler, packet->current_task,
        packet->copy_ops, packet->platform, packet->user_rsp, packet->user_rip,
        packet->user_rflags, packet->syscall_number, packet->argument1,
        packet->argument2, packet->out_result);
    return status == NUS_X86_64_GS_BRIDGE_OK
        ? NUS_X86_64_SYSCALL_C_ADAPTER_OK
        : NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE;
}
