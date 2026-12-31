/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_RESCHEDULE_SAFE_POINT_H
#define NUSANTARA_X86_64_NATIVE_RESCHEDULE_SAFE_POINT_H
#include <stdint.h>
#include "native-reschedule-gate.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_safe_point_status {
 NUS_X86_64_SAFE_POINT_DISPATCHED=0,
 NUS_X86_64_SAFE_POINT_NO_REQUEST=1,
 NUS_X86_64_SAFE_POINT_INVALID_ARGUMENT=-1,
 NUS_X86_64_SAFE_POINT_GATE_FAILURE=-2,
 NUS_X86_64_SAFE_POINT_DISPATCH_FAILED=-3
} nus_x86_64_safe_point_status;
/* Callback must run only on a serialized kernel task stack, never in IRQ context.
 * Return zero when dispatch/handoff completed, nonzero when it did not.
 */
typedef int (*nus_x86_64_safe_point_dispatch_fn)(void *context);
nus_x86_64_safe_point_status nus_x86_64_reschedule_safe_point(
 nus_x86_64_reschedule_gate *gate,
 nus_x86_64_safe_point_dispatch_fn dispatch,
 void *dispatch_context);
#ifdef __cplusplus
}
#endif
#endif
