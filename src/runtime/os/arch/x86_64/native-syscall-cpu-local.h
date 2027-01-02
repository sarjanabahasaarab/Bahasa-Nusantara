/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_SYSCALL_CPU_LOCAL_H
#define NUSANTARA_X86_64_SYSCALL_CPU_LOCAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_X86_64_SYSCALL_CPU_LOCAL_MAGIC UINT64_C(0x4e55535343505531)
#define NUS_X86_64_SYSCALL_USER_MIN UINT64_C(0x1000)
#define NUS_X86_64_SYSCALL_USER_LIMIT UINT64_C(0x0000800000000000)
#define NUS_X86_64_SYSCALL_KERNEL_MIN UINT64_C(0xffff800000000000)
#define NUS_X86_64_SYSCALL_RFLAGS_RESERVED_ONE UINT64_C(0x2)
#define NUS_X86_64_SYSCALL_RFLAGS_FORBIDDEN UINT64_C(0x0000000000077000)

typedef enum nus_x86_64_syscall_cpu_status {
    NUS_X86_64_SYSCALL_CPU_OK = 0,
    NUS_X86_64_SYSCALL_CPU_INVALID_ARGUMENT,
    NUS_X86_64_SYSCALL_CPU_INVALID_STATE,
    NUS_X86_64_SYSCALL_CPU_GENERATION_EXHAUSTED
} nus_x86_64_syscall_cpu_status;

typedef enum nus_x86_64_syscall_cpu_phase {
    NUS_X86_64_SYSCALL_CPU_IDLE = 0,
    NUS_X86_64_SYSCALL_CPU_IN_SYSCALL,
    NUS_X86_64_SYSCALL_CPU_RETURN_READY
} nus_x86_64_syscall_cpu_phase;

/*
 * Owned by exactly one logical CPU. Access only with that CPU's preemption
 * and migration disabled and with the caller's interrupt/entry policy applied.
 * This structure does not itself configure GS_BASE or make memory per-CPU.
 */
typedef struct nus_x86_64_syscall_cpu_local {
    uint64_t magic;
    uint64_t cpu_id;
    uint64_t kernel_stack_top;
    uint64_t generation;
    uint64_t current_task_id;
    uint64_t current_process_id;
    uint64_t user_rsp;
    uint64_t user_rip;
    uint64_t user_rflags;
    uint64_t syscall_number;
    uint64_t argument1;
    uint64_t argument2;
    int64_t return_value;
    nus_x86_64_syscall_cpu_phase phase;
} nus_x86_64_syscall_cpu_local_t;

/* Initialize once during serialized CPU bring-up, before enabling user entry. */
nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_init(
    nus_x86_64_syscall_cpu_local_t *local, uint64_t cpu_id,
    uint64_t kernel_stack_top);

/* Begin one syscall; only IDLE may transition to IN_SYSCALL. */
nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_begin(
    nus_x86_64_syscall_cpu_local_t *local, uint64_t task_id,
    uint64_t process_id, uint64_t user_rsp, uint64_t user_rip,
    uint64_t user_rflags, uint64_t syscall_number,
    uint64_t argument1, uint64_t argument2);

/* Publish a return value; only IN_SYSCALL may transition to RETURN_READY. */
nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_finish(
    nus_x86_64_syscall_cpu_local_t *local, int64_t return_value);

/* Retire the return frame after assembly has copied it to the hardware frame. */
nus_x86_64_syscall_cpu_status nus_x86_64_syscall_cpu_local_retire(
    nus_x86_64_syscall_cpu_local_t *local);

#ifdef __cplusplus
}
#endif
#endif
