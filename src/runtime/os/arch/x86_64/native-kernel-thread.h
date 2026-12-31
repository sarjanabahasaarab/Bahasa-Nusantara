/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_KERNEL_THREAD_H
#define NUSANTARA_X86_64_NATIVE_KERNEL_THREAD_H
#include <stddef.h>
#include <stdint.h>
#include "native-context-switch.h"
#include "../../scheduler/scheduler.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_kernel_thread_status {
 NUS_X86_64_KERNEL_THREAD_OK=0,
 NUS_X86_64_KERNEL_THREAD_INVALID_ARGUMENT=-1,
 NUS_X86_64_KERNEL_THREAD_STACK_TOO_SMALL=-2,
 NUS_X86_64_KERNEL_THREAD_STACK_OVERFLOW=-3,
 NUS_X86_64_KERNEL_THREAD_SCHEDULER_FAILURE=-4
} nus_x86_64_kernel_thread_status;
/* stack memory must be writable and pinned. Entry and exit trampoline must not return. */
nus_x86_64_kernel_thread_status nus_x86_64_kernel_context_init(
 nus_x86_64_kernel_context *context,void *stack_base,size_t stack_bytes,
 void (*entry)(void),void (*exit_trampoline)(void));
/* Initializes then registers with the existing scheduler; clears context on failure. */
nus_x86_64_kernel_thread_status nus_x86_64_scheduler_add_kernel_thread(
 nusantara_os_scheduler_t *scheduler,nus_x86_64_kernel_context *context,
 void *stack_base,size_t stack_bytes,void (*entry)(void),
 void (*exit_trampoline)(void),uint32_t quantum,uint64_t *task_id);
#ifdef __cplusplus
}
#endif
#endif
