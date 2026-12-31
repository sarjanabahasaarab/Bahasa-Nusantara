/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_GS_CPU_LOCAL_ABI_H
#define NUSANTARA_X86_64_GS_CPU_LOCAL_ABI_H

#include <stddef.h>
#include <stdint.h>
#include "native-syscall-cpu-local.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_X86_64_IA32_GS_BASE UINT32_C(0xc0000101)
#define NUS_X86_64_IA32_KERNEL_GS_BASE UINT32_C(0xc0000102)
#define NUS_X86_64_GS_SYSCALL_STACK_OFFSET 0u
#define NUS_X86_64_GS_USER_RSP_OFFSET 8u
#define NUS_X86_64_GS_EXTENDED_STATE_OFFSET 16u

/*
 * Hardware ABI prefix consumed by existing bootstrap instructions:
 *   mov rsp, gs:[0]   -> syscall_stack_top
 *   mov gs:[8], rsp   -> saved_user_rsp
 *
 * Keep this prefix stable. The extended state is referenced, not embedded,
 * so the legacy GS offsets remain unchanged.
 */
typedef struct nus_x86_64_gs_cpu_local_abi {
    uint64_t syscall_stack_top;
    uint64_t saved_user_rsp;
    nus_x86_64_syscall_cpu_local_t *extended_state;
    uint64_t cpu_id;
    uint64_t abi_version;
} nus_x86_64_gs_cpu_local_abi_t;

typedef enum nus_x86_64_gs_cpu_local_status {
    NUS_X86_64_GS_CPU_LOCAL_OK = 0,
    NUS_X86_64_GS_CPU_LOCAL_INVALID_ARGUMENT,
    NUS_X86_64_GS_CPU_LOCAL_INVALID_STATE
} nus_x86_64_gs_cpu_local_status;

#define NUS_X86_64_GS_CPU_LOCAL_ABI_VERSION UINT64_C(1)

_Static_assert(offsetof(nus_x86_64_gs_cpu_local_abi_t, syscall_stack_top) == 0u,
    "GS:[0] must remain syscall_stack_top");
_Static_assert(offsetof(nus_x86_64_gs_cpu_local_abi_t, saved_user_rsp) == 8u,
    "GS:[8] must remain saved_user_rsp");
_Static_assert(offsetof(nus_x86_64_gs_cpu_local_abi_t, extended_state) == 16u,
    "extended state pointer must follow legacy GS prefix");

nus_x86_64_gs_cpu_local_status nus_x86_64_gs_cpu_local_init(
    nus_x86_64_gs_cpu_local_abi_t *abi, uint64_t syscall_stack_top,
    uint64_t cpu_id, nus_x86_64_syscall_cpu_local_t *extended_state);

/* Validate the exact object that the platform intends to publish to GS_BASE. */
nus_x86_64_gs_cpu_local_status nus_x86_64_gs_cpu_local_validate(
    const nus_x86_64_gs_cpu_local_abi_t *abi);

#ifdef __cplusplus
}
#endif
#endif
