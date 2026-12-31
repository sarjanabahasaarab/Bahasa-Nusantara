/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_SYSCALL_C_ADAPTER_H
#define NUSANTARA_X86_64_SYSCALL_C_ADAPTER_H
#include <stddef.h>
#include <stdint.h>
#include "native-syscall-gs-dispatch-bridge.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_SYSCALL_C_PACKET_MAGIC UINT64_C(0x4e55535359534350)
#define NUS_X86_64_SYSCALL_C_PACKET_ABI_VERSION UINT64_C(1)
/* System V AMD64: RDI=packet pointer, RAX=adapter status. The caller must
 * provide a kernel-owned, 8-byte-aligned packet whose lifetime is pinned
 * until dispatch returns. The entry shim must independently obey SysV stack
 * alignment: RSP is 16-byte aligned immediately before CALL. */
typedef struct nus_x86_64_syscall_c_call_packet {
    uint64_t magic;
    uint64_t abi_version;
    uint64_t packet_size;
    uint64_t reserved;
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
_Static_assert(offsetof(nus_x86_64_syscall_c_call_packet_t, magic) == 0u, "packet magic offset");
_Static_assert(offsetof(nus_x86_64_syscall_c_call_packet_t, abi_version) == 8u, "packet version offset");
_Static_assert(offsetof(nus_x86_64_syscall_c_call_packet_t, packet_size) == 16u, "packet size offset");
_Static_assert(offsetof(nus_x86_64_syscall_c_call_packet_t, abi) == 32u, "packet payload offset");
_Static_assert(offsetof(nus_x86_64_syscall_c_call_packet_t, out_result) == 128u, "packet result offset");
_Static_assert(sizeof(nus_x86_64_syscall_c_call_packet_t) == 136u, "packet ABI size");
_Static_assert(_Alignof(nus_x86_64_syscall_c_call_packet_t) >= 8u, "packet alignment");
nus_x86_64_syscall_c_adapter_status nus_x86_64_syscall_c_adapter_dispatch(
    const nus_x86_64_syscall_c_call_packet_t *packet);
#ifdef __cplusplus
}
#endif
#endif
