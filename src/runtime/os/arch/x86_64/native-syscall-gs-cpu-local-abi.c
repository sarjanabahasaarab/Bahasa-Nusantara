/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-gs-cpu-local-abi.h"

#include <string.h>

static int kernel_canonical(uint64_t value) {
    return value >= NUS_X86_64_SYSCALL_KERNEL_MIN;
}

nus_x86_64_gs_cpu_local_status nus_x86_64_gs_cpu_local_init(
    nus_x86_64_gs_cpu_local_abi_t *abi, uint64_t syscall_stack_top,
    uint64_t cpu_id, nus_x86_64_syscall_cpu_local_t *extended_state) {
    if (abi == NULL || extended_state == NULL ||
        !kernel_canonical(syscall_stack_top) ||
        (syscall_stack_top & UINT64_C(0xf)) != 0u ||
        ((uintptr_t)extended_state & (uintptr_t)7u) != 0u ||
        !kernel_canonical((uint64_t)(uintptr_t)extended_state)) {
        return NUS_X86_64_GS_CPU_LOCAL_INVALID_ARGUMENT;
    }
    if (extended_state->magic != NUS_X86_64_SYSCALL_CPU_LOCAL_MAGIC ||
        extended_state->cpu_id != cpu_id ||
        extended_state->kernel_stack_top != syscall_stack_top ||
        extended_state->phase != NUS_X86_64_SYSCALL_CPU_IDLE) {
        return NUS_X86_64_GS_CPU_LOCAL_INVALID_STATE;
    }
    memset(abi, 0, sizeof(*abi));
    abi->syscall_stack_top = syscall_stack_top;
    abi->extended_state = extended_state;
    abi->cpu_id = cpu_id;
    abi->abi_version = NUS_X86_64_GS_CPU_LOCAL_ABI_VERSION;
    return NUS_X86_64_GS_CPU_LOCAL_OK;
}

nus_x86_64_gs_cpu_local_status nus_x86_64_gs_cpu_local_validate(
    const nus_x86_64_gs_cpu_local_abi_t *abi) {
    if (abi == NULL || !kernel_canonical((uint64_t)(uintptr_t)abi) ||
        ((uintptr_t)abi & (uintptr_t)7u) != 0u ||
        !kernel_canonical(abi->syscall_stack_top) ||
        (abi->syscall_stack_top & UINT64_C(0xf)) != 0u ||
        abi->extended_state == NULL ||
        !kernel_canonical((uint64_t)(uintptr_t)abi->extended_state) ||
        ((uintptr_t)abi->extended_state & (uintptr_t)7u) != 0u) {
        return NUS_X86_64_GS_CPU_LOCAL_INVALID_ARGUMENT;
    }
    if (abi->abi_version != NUS_X86_64_GS_CPU_LOCAL_ABI_VERSION ||
        abi->extended_state->magic != NUS_X86_64_SYSCALL_CPU_LOCAL_MAGIC ||
        abi->extended_state->cpu_id != abi->cpu_id ||
        abi->extended_state->kernel_stack_top != abi->syscall_stack_top) {
        return NUS_X86_64_GS_CPU_LOCAL_INVALID_STATE;
    }
    return NUS_X86_64_GS_CPU_LOCAL_OK;
}
