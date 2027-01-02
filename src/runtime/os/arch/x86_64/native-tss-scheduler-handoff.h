/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_TSS_SCHEDULER_HANDOFF_H
#define NUSANTARA_X86_64_NATIVE_TSS_SCHEDULER_HANDOFF_H
#include <stdint.h>
#include "native-gdt-tss.h"
#include "../../scheduler/scheduler.h"
#include "native-context-switch.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_tss_handoff_status {
 NUS_X86_64_TSS_HANDOFF_OK=0,
 NUS_X86_64_TSS_HANDOFF_INVALID_ARGUMENT=-1,
 NUS_X86_64_TSS_HANDOFF_NO_RUNNABLE_TASK=-2,
 NUS_X86_64_TSS_HANDOFF_INVALID_CONTEXT=-3,
 NUS_X86_64_TSS_HANDOFF_STACK_RESOLUTION_FAILED=-4,
 NUS_X86_64_TSS_HANDOFF_TSS_UPDATE_FAILED=-5
} nus_x86_64_tss_handoff_status;
/* Resolve the selected kernel thread's exclusive stack top. It must be a
 * mapped, writable, canonical upper-half ring-0 address, 16-byte aligned.
 * Handoff independently enforces canonicality and alignment before RSP0.
 */
typedef int (*nus_x86_64_resolve_kernel_stack_top_fn)(
 void *architecture_context,uint64_t *stack_top,void *resolver_context);
/* Update the current CPU's TSS.RSP0. A nonzero return may follow a partial
 * hardware/software side effect: the caller must fail-stop this CPU and must
 * not continue or retry scheduling on the assumption that the old RSP0 holds.
 * The implementation should update its installed per-CPU TSS.
 */
typedef int (*nus_x86_64_install_rsp0_fn)(uint64_t stack_top,void *tss_context);
/* Select, validate, install RSP0, then switch. Caller serializes scheduler
 * and guarantees this is running on the active task's kernel stack. Any
 * failure after scheduler selection must be treated as fatal by the caller:
 * scheduler state may have advanced and a failed TSS update may be partial.
 * selected_task_id is published only after successful RSP0 installation.
 */
nus_x86_64_tss_handoff_status nus_x86_64_scheduler_yield_with_tss(
 nusantara_os_scheduler_t *scheduler,nus_x86_64_kernel_context *active_context,
 nus_x86_64_resolve_kernel_stack_top_fn resolve_stack_top,void *resolver_context,
 nus_x86_64_install_rsp0_fn install_rsp0,void *tss_context,
 uint64_t *selected_task_id);
#ifdef __cplusplus
}
#endif
#endif
