/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_KERNEL_THREAD_LIFECYCLE_H
#define NUSANTARA_X86_64_NATIVE_KERNEL_THREAD_LIFECYCLE_H
#include <stdint.h>
#include "../../scheduler/scheduler.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_thread_lifecycle_status {
 NUS_X86_64_THREAD_LIFECYCLE_OK=0,
 NUS_X86_64_THREAD_LIFECYCLE_INVALID_ARGUMENT=-1,
 NUS_X86_64_THREAD_LIFECYCLE_NOT_TERMINATED=-2,
 NUS_X86_64_THREAD_LIFECYCLE_SWITCH_NOT_ACKNOWLEDGED=-3,
 NUS_X86_64_THREAD_LIFECYCLE_STILL_CURRENT=-4,
 NUS_X86_64_THREAD_LIFECYCLE_RELEASE_FAILED=-5,
 NUS_X86_64_THREAD_LIFECYCLE_SCHEDULER_FAILURE=-6
} nus_x86_64_thread_lifecycle_status;
/* A release callback must be idempotent if it can fail after partial cleanup.
 * It is invoked only after the scheduler confirms the task left its own stack.
 */
typedef int (*nus_x86_64_thread_release_fn)(void *architecture_context,
 void *stack_base,void *release_context);
/* Mark a task terminated. This does not free its stack or architecture context. */
nus_x86_64_thread_lifecycle_status nus_x86_64_kernel_thread_terminate(
 nusantara_os_scheduler_t *scheduler,uint64_t task_id);
/* Reap only after switch acknowledgement and after the task is no longer current.
 * Caller serializes this operation against scheduler mutations.
 */
nus_x86_64_thread_lifecycle_status nus_x86_64_kernel_thread_reap(
 nusantara_os_scheduler_t *scheduler,uint64_t task_id,void *expected_context,
 void *stack_base,nus_x86_64_thread_release_fn release_resources,
 void *release_context);
#ifdef __cplusplus
}
#endif
#endif
