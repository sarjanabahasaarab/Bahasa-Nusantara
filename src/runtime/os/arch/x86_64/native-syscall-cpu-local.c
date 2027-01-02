/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-cpu-local.h"

#include <stddef.h>
#include <string.h>

static int valid_local(const nus_x86_64_syscall_cpu_local_t *local) {
    return local != NULL && local->magic == NUS_X86_64_SYSCALL_CPU_LOCAL_MAGIC;
}

static int valid_user_address(uint64_t address) {
    return address >= NUS_X86_64_SYSCALL_USER_MIN &&
           address < NUS_X86_64_SYSCALL_USER_LIMIT;
}

nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_init(
    nus_x86_64_syscall_cpu_local_t *local, uint64_t cpu_id,
    uint64_t kernel_stack_top) {
    if (local == NULL || kernel_stack_top < NUS_X86_64_SYSCALL_KERNEL_MIN ||
        (kernel_stack_top & UINT64_C(0xf)) != 0u) {
        return NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT;
    }
    memset(local, 0, sizeof(*local));
    local->cpu_id = cpu_id;
    local->kernel_stack_top = kernel_stack_top;
    local->phase = NUS_X86_64_SYSCALL_CPU_IDLE;
    local->magic = NUS_X86_64_SYSCALL_CPU_LOCAL_MAGIC;
    return NUS_X86_64_SYSCALL_CPU_OK;
}

nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_begin(
    nus_x86_64_syscall_cpu_local_t *local, uint64_t task_id,
    uint64_t process_id, uint64_t user_rsp, uint64_t user_rip,
    uint64_t user_rflags, uint64_t syscall_number,
    uint64_t argument1, uint64_t argument2) {
    if (!valid_local(local) || task_id == 0u || process_id == 0u ||
        !valid_user_address(user_rsp) || !valid_user_address(user_rip) ||
        (user_rflags & NUS_X86_64_SYSCALL_RFLAGS_RESERVED_ONE) == 0u ||
        (user_rflags & NUS_X86_64_SYSCALL_RFLAGS_FORBIDDEN) != 0u) {
        return NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT;
    }
    if (local->phase != NUS_X86_64_SYSCALL_CPU_IDLE) {
        return NUS_X86_64_SYSCALL_CPU_INVALID_STATE;
    }
    if (local->generation == UINT64_MAX) {
        return NUS_X86_64_SYSCALL_CPU_GENERATION_EXHAUSTED;
    }
    ++local->generation;
    local->current_task_id = task_id;
    local->current_process_id = process_id;
    local->user_rsp = user_rsp;
    local->user_rip = user_rip;
    local->user_rflags = user_rflags;
    local->syscall_number = syscall_number;
    local->argument1 = argument1;
    local->argument2 = argument2;
    local->return_value = 0;
    local->phase = NUS_X86_64_SYSCALL_CPU_IN_SYSCALL;
    return NUS_X86_64_SYSCALL_CPU_OK;
}

nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_finish(
    nus_x86_64_syscall_cpu_local_t *local, int64_t return_value) {
    if (!valid_local(local)) {
        return NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT;
    }
    if (local->phase != NUS_X86_64_SYSCALL_CPU_IN_SYSCALL) {
        return NUS_X86_64_SYSCALL_CPU_INVALID_STATE;
    }
    local->return_value = return_value;
    local->phase = NUS_X86_64_SYSCALL_CPU_RETURN_READY;
    return NUS_X86_64_SYSCALL_CPU_OK;
}

nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_retire(
    nus_x86_64_syscall_cpu_local_t *local) {
    if (!valid_local(local)) {
        return NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT;
    }
    if (local->phase != NUS_X86_64_SYSCALL_CPU_RETURN_READY) {
        return NUS_X86_64_SYSCALL_CPU_INVALID_STATE;
    }
    local->current_task_id = 0u;
    local->current_process_id = 0u;
    local->user_rsp = 0u;
    local->user_rip = 0u;
    local->user_rflags = 0u;
    local->syscall_number = 0u;
    local->argument1 = 0u;
    local->argument2 = 0u;
    local->return_value = 0;
    local->phase = NUS_X86_64_SYSCALL_CPU_IDLE;
    return NUS_X86_64_SYSCALL_CPU_OK;
}
