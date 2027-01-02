/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_SYSCALL_GS_DISPATCH_BRIDGE_H
#define NUSANTARA_X86_64_SYSCALL_GS_DISPATCH_BRIDGE_H
#include "native-syscall-gs-cpu-local-abi.h"
#include "native-syscall-dispatcher.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_gs_dispatch_bridge_status {
 NUS_X86_64_GS_BRIDGE_OK=0,
 NUS_X86_64_GS_BRIDGE_INVALID_ARGUMENT,
 NUS_X86_64_GS_BRIDGE_INVALID_CPU_LOCAL,
 NUS_X86_64_GS_BRIDGE_CONTEXT_FAILURE,
 NUS_X86_64_GS_BRIDGE_STATE_FAILURE,
 NUS_X86_64_GS_BRIDGE_EXIT_HANDOFF_RETURNED,
 NUS_X86_64_GS_BRIDGE_CPU_OWNERSHIP_MISMATCH
} nus_x86_64_gs_dispatch_bridge_status;
/*
 * C-side bridge contract for the eventual assembly entry. Caller must run on
 * the CPU owning abi, pin the task/address-space lifetime, serialize scheduler
 * and process-table mutations, and keep interrupts/preemption policy safe.
 * EXIT_HANDOFF_RETURNED is fail-stop: the CPU-local state remains IN_SYSCALL
 * and the caller must not restore the user frame or return to Ring 3.
 * A claimed scheduler must be entered from its owner CPU; a mismatch returns
 * CPU_OWNERSHIP_MISMATCH before changing the per-CPU syscall state.
 * This function does not read GS_BASE or perform a context switch.
 */
nus_x86_64_gs_dispatch_bridge_status nus_x86_64_syscall_gs_dispatch_bridge(
 const nus_x86_64_gs_cpu_local_abi_t *abi,
 const nusantara_os_process_manager_t *manager,
 const nusantara_os_scheduler_t *scheduler,
 const nusantara_os_task_t *current_task,
 const nus_x86_64_paged_user_copy_ops *copy_ops,
 const nus_x86_64_syscall_platform_ops *platform,
 uint64_t user_rsp,uint64_t user_rip,uint64_t user_rflags,
 uint64_t number,uint64_t arg1,uint64_t arg2,
 nus_x86_64_syscall_result *out_result);
#ifdef __cplusplus
}
#endif
#endif
