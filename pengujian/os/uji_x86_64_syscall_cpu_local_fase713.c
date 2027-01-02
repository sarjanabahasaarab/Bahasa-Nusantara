/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-syscall-cpu-local.h"

int main(void) {
    nus_x86_64_syscall_cpu_local_t cpu0, cpu1, invalid;
    assert(nus_x86_64_syscall_cpu_local_init(&cpu0, 0u,
        UINT64_C(0xffff800000100000)) == NUS_X86_64_SYSCALL_CPU_OK);
    assert(nus_x86_64_syscall_cpu_local_init(&cpu1, 1u,
        UINT64_C(0xffff800000200000)) == NUS_X86_64_SYSCALL_CPU_OK);
    assert(cpu0.cpu_id == 0u && cpu1.cpu_id == 1u);
    assert(cpu0.kernel_stack_top != cpu1.kernel_stack_top);
    assert(cpu0.phase == NUS_X86_64_SYSCALL_CPU_IDLE);
    {
        nus_x86_64_syscall_cpu_local_t before = cpu0;
        assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 0u, 21u,
            0x700000u, 0x401000u, 0x202u, 2u, 0u, 0u) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
        assert(memcmp(&cpu0, &before, sizeof(cpu0)) == 0);
        assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 11u, 0u,
            0x700000u, 0x401000u, 0x202u, 2u, 0u, 0u) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
        assert(memcmp(&cpu0, &before, sizeof(cpu0)) == 0);
        /* Invalid magic must reject both transitions without changing any byte. */
    invalid = cpu0;
    invalid.magic ^= UINT64_C(1);
    {
        nus_x86_64_syscall_cpu_local_t before = invalid;
        assert(nus_x86_64_syscall_cpu_local_finish(&invalid, 77) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
        assert(memcmp(&invalid, &before, sizeof(invalid)) == 0);
        assert(nus_x86_64_syscall_cpu_local_retire(&invalid) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
        assert(memcmp(&invalid, &before, sizeof(invalid)) == 0);
    }
    /* IDLE rejects finish and retire without partial state mutation. */
    {
        nus_x86_64_syscall_cpu_local_t before = cpu0;
        assert(nus_x86_64_syscall_cpu_local_finish(&cpu0, 77) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_STATE);
        assert(memcmp(&cpu0, &before, sizeof(cpu0)) == 0);
        assert(nus_x86_64_syscall_cpu_local_retire(&cpu0) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_STATE);
        assert(memcmp(&cpu0, &before, sizeof(cpu0)) == 0);
    }
    assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 11u, 21u,
            0x700000u, 0x401000u, 0x3202u, 2u, 0u, 0u) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
        assert(memcmp(&cpu0, &before, sizeof(cpu0)) == 0);
    }

    assert(nus_x86_64_syscall_cpu_local_init(&invalid, 0u, 0x400000u) ==
        NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
    assert(nus_x86_64_syscall_cpu_local_init(&invalid, 0u,
        UINT64_C(0xffff800000100008)) == NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);

    assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 11u, 21u,
        0x700000u, 0x401000u, 0x202u, 6u, 0x500000u, 128u) ==
        NUS_X86_64_SYSCALL_CPU_OK);
    assert(cpu0.phase == NUS_X86_64_SYSCALL_CPU_IN_SYSCALL);
    assert(cpu0.current_task_id == 11u && cpu0.current_process_id == 21u);
    assert(cpu0.user_rsp == 0x700000u && cpu0.user_rip == 0x401000u);
    assert(cpu0.syscall_number == 6u && cpu0.argument1 == 0x500000u &&
        cpu0.argument2 == 128u);

    assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 12u, 22u,
        0x710000u, 0x402000u, 0x202u, 2u, 0u, 0u) ==
        NUS_X86_64_SYSCALL_CPU_INVALID_STATE);
    /* IN_SYSCALL rejects retire without changing the active frame. */
    {
        nus_x86_64_syscall_cpu_local_t before = cpu0;
        assert(nus_x86_64_syscall_cpu_local_retire(&cpu0) ==
            NUS_X86_64_SYSCALL_CPU_INVALID_STATE);
        assert(memcmp(&cpu0, &before, sizeof(cpu0)) == 0);
    }
    assert(nus_x86_64_syscall_cpu_local_finish(&cpu0, 9) ==
        NUS_X86_64_SYSCALL_CPU_OK);
    assert(cpu0.phase == NUS_X86_64_SYSCALL_CPU_RETURN_READY);
    assert(cpu0.return_value == 9);
    assert(nus_x86_64_syscall_cpu_local_finish(&cpu0, 10) ==
        NUS_X86_64_SYSCALL_CPU_INVALID_STATE);
    assert(nus_x86_64_syscall_cpu_local_retire(&cpu0) ==
        NUS_X86_64_SYSCALL_CPU_OK);
    assert(cpu0.phase == NUS_X86_64_SYSCALL_CPU_IDLE);
    assert(cpu0.current_task_id == 0u && cpu0.current_process_id == 0u);
    assert(cpu0.user_rsp == 0u && cpu0.user_rip == 0u);

    assert(nus_x86_64_syscall_cpu_local_begin(&cpu1, 31u, 41u,
        0x720000u, 0x403000u, 0x202u, 2u, 0u, 0u) ==
        NUS_X86_64_SYSCALL_CPU_OK);
    assert(cpu1.current_task_id == 31u && cpu1.current_process_id == 41u);
    assert(cpu0.current_task_id == 0u);

    assert(nus_x86_64_syscall_cpu_local_begin(&cpu1, 32u, 42u,
        0x720000u, 0x403000u, 0x202u, 2u, 0u, 0u) ==
        NUS_X86_64_SYSCALL_CPU_INVALID_STATE);
    assert(nus_x86_64_syscall_cpu_local_finish(&cpu1, -38) ==
        NUS_X86_64_SYSCALL_CPU_OK);
    assert(nus_x86_64_syscall_cpu_local_retire(&cpu1) ==
        NUS_X86_64_SYSCALL_CPU_OK);

    assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 11u, 21u,
        0u, 0x401000u, 0x202u, 2u, 0u, 0u) ==
        NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);
    assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 11u, 21u,
        0x700000u, UINT64_C(0x0000800000000000), 0x202u, 2u, 0u, 0u) ==
        NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT);

    cpu0.generation = UINT64_MAX;
    {
        nus_x86_64_syscall_cpu_local_t before = cpu0;
        assert(nus_x86_64_syscall_cpu_local_begin(&cpu0, 11u, 21u,
            0x700000u, 0x401000u, 0x202u, 2u, 0u, 0u) ==
            NUS_X86_64_SYSCALL_CPU_GENERATION_EXHAUSTED);
        assert(memcmp(&cpu0, &before, sizeof(cpu0)) == 0);
    }
    assert(cpu0.phase == NUS_X86_64_SYSCALL_CPU_IDLE);
    return 0;
}
