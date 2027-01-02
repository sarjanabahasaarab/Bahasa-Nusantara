/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_SYSCALL_RUNTIME_BRIDGE_H
#define NUSANTARA_X86_64_SYSCALL_RUNTIME_BRIDGE_H
#include "native-syscall-cpu-local.h"
#include "native-syscall-dispatcher.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_syscall_runtime_status {
 NUS_X86_64_SYSCALL_RUNTIME_OK=0,
 NUS_X86_64_SYSCALL_RUNTIME_INVALID_ARGUMENT,
 NUS_X86_64_SYSCALL_RUNTIME_INVALID_CPU_STATE,
 NUS_X86_64_SYSCALL_RUNTIME_CONTEXT_MISMATCH,
 NUS_X86_64_SYSCALL_RUNTIME_EXIT_HANDOFF_RETURNED
} nus_x86_64_syscall_runtime_status;
/*
 * Dispatch a captured syscall only when CPU-local identity agrees with the
 * scheduler's current task and process. Caller must run on the owning CPU
 * with preemption/migration disabled and all referenced objects serialized.
 * This function does not enter/leave hardware SYSCALL or switch address spaces.
 */
nus_x86_64_syscall_runtime_status nus_x86_64_syscall_dispatch_from_cpu_local(
 nus_x86_64_syscall_cpu_local_t *cpu_local,
 const nusantara_os_process_manager_t *manager,
 const nusantara_os_scheduler_t *scheduler,
 const nusantara_os_task_t *current_task,
 const nus_x86_64_paged_user_copy_ops *copy_ops,
 const nus_x86_64_syscall_platform_ops *platform);
#ifdef __cplusplus
}
#endif
#endif
