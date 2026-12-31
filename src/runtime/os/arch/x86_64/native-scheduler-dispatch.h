/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_SCHEDULER_DISPATCH_H
#define NUSANTARA_X86_64_NATIVE_SCHEDULER_DISPATCH_H
#include <stdint.h>
#include "../../scheduler/scheduler.h"
#include "native-context-switch.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_dispatch_status {
 NUS_X86_64_DISPATCH_OK=0,
 NUS_X86_64_DISPATCH_INVALID_ARGUMENT=-1,
 NUS_X86_64_DISPATCH_NO_RUNNABLE_TASK=-2,
 NUS_X86_64_DISPATCH_INVALID_CONTEXT=-3
} nus_x86_64_dispatch_status;
/* Called on the currently executing task's stack with scheduler mutations serialized.
   Returns only when this task is selected again. Idle/interrupt handoff is separate. */
nus_x86_64_dispatch_status nus_x86_64_scheduler_yield(
 nusantara_os_scheduler_t *scheduler,nus_x86_64_kernel_context *active_context,
 uint64_t *selected_task_id);
#ifdef __cplusplus
}
#endif
#endif
