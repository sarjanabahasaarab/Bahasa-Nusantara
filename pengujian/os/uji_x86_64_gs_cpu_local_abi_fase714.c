/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "native-syscall-gs-cpu-local-abi.h"

int main(void) {
    nus_x86_64_syscall_cpu_local_t state0, state1;
    nus_x86_64_gs_cpu_local_abi_t abi0, abi1;

    assert(nus_x86_64_syscall_cpu_local_init(&state0, 0u,
        UINT64_C(0xffff800000100000)) == NUS_X86_64_SYSCALL_CPU_OK);
    assert(nus_x86_64_syscall_cpu_local_init(&state1, 1u,
        UINT64_C(0xffff800000200000)) == NUS_X86_64_SYSCALL_CPU_OK);

    assert(nus_x86_64_gs_cpu_local_init(&abi0,
        UINT64_C(0xffff800000100000), 0u, &state0) ==
        NUS_X86_64_GS_CPU_LOCAL_OK);
    assert(nus_x86_64_gs_cpu_local_init(&abi1,
        UINT64_C(0xffff800000200000), 1u, &state1) ==
        NUS_X86_64_GS_CPU_LOCAL_OK);

    assert((uintptr_t)&abi0.syscall_stack_top -
        (uintptr_t)&abi0 == NUS_X86_64_GS_SYSCALL_STACK_OFFSET);
    assert((uintptr_t)&abi0.saved_user_rsp -
        (uintptr_t)&abi0 == NUS_X86_64_GS_USER_RSP_OFFSET);
    assert((uintptr_t)&abi0.extended_state -
        (uintptr_t)&abi0 == NUS_X86_64_GS_EXTENDED_STATE_OFFSET);
    assert(abi0.extended_state == &state0 && abi1.extended_state == &state1);
    assert(abi0.cpu_id == 0u && abi1.cpu_id == 1u);
    assert(nus_x86_64_gs_cpu_local_validate(&abi0) ==
        NUS_X86_64_GS_CPU_LOCAL_OK);
    assert(nus_x86_64_gs_cpu_local_validate(&abi1) ==
        NUS_X86_64_GS_CPU_LOCAL_OK);

    abi0.abi_version++;
    assert(nus_x86_64_gs_cpu_local_validate(&abi0) ==
        NUS_X86_64_GS_CPU_LOCAL_INVALID_STATE);
    abi0.abi_version = NUS_X86_64_GS_CPU_LOCAL_ABI_VERSION;
    abi0.syscall_stack_top += 8u;
    assert(nus_x86_64_gs_cpu_local_validate(&abi0) ==
        NUS_X86_64_GS_CPU_LOCAL_INVALID_ARGUMENT);
    return 0;
}
