/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_SYSCALL_C_ADAPTER_H
#define NUSANTARA_X86_64_SYSCALL_C_ADAPTER_H

#include <stddef.h>
#include <stdint.h>
#include "native-syscall-gs-dispatch-bridge.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * System V AMD64 adapter ABI:
 *   RDI = pointer to this packet
 *   RAX = adapter status on return
 *
 * The packet carries all values that would otherwise exceed the six integer
 * argument registers. The C compiler owns the internal call sequence to the
 * typed GS bridge and therefore performs the required stack argument placement.
 */
typedef struct nus_x86_64_syscall_c_call_packet {
    const nus_x86_64_gs_cpu_local_abi_t *abi;
    const nusantara_os_process_manager_t *manager;
    const nusantara_os_scheduler_t *scheduler;
    const nusantara_os_task_t *current_task;
    const nus_x86_64_paged_user_copy_ops *copy_ops;
    const nus_x86_64_syscall_platform_ops *platform;
    uint64_t user_rsp;
    uint64_t user_rip;
    uint64_t user_rflags;
    uint64_t syscall_number;
    uint64_t argument1;
    uint64_t argument2;
    nus_x86_64_syscall_result *out_result;
} nus_x86_64_syscall_c_call_packet_t;

typedef enum nus_x86_64_syscall_c_adapter_status {
    NUS_X86_64_SYSCALL_C_ADAPTER_OK = 0,
    NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT,
    NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE
} nus_x86_64_syscall_c_adapter_status;

_Static_assert(offsetof(nus_x86_64_syscall_c_call_packet_t, abi) == 0u,
    "adapter packet begins with ABI pointer");
_Static_assert(sizeof(nus_x86_64_syscall_c_call_packet_t) % 8u == 0u,
    "adapter packet must be qword sized");

nus_x86_64_syscall_c_adapter_status
nus_x86_64_syscall_c_adapter_dispatch(
    const nus_x86_64_syscall_c_call_packet_t *packet);

#ifdef __cplusplus
}
#endif
#endif
