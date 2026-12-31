/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_RESCHEDULE_GATE_H
#define NUSANTARA_X86_64_NATIVE_RESCHEDULE_GATE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_reschedule_gate_status {
 NUS_X86_64_RESCHEDULE_GATE_OK=0,
 NUS_X86_64_RESCHEDULE_GATE_INVALID_ARGUMENT=-1,
 NUS_X86_64_RESCHEDULE_GATE_INVALID_STATE=-2
} nus_x86_64_reschedule_gate_status;
/*
 * Per-CPU, interrupt-local latch. The interrupt path may request a reschedule;
 * only a kernel safe point may consume it and call the cooperative dispatcher.
 * Access must be serialized on the owning CPU with local interrupts disabled
 * while consuming. Do not share one gate between CPUs.
 */
typedef struct nus_x86_64_reschedule_gate {
 uint32_t pending;
 uint32_t reserved;
} nus_x86_64_reschedule_gate;
nus_x86_64_reschedule_gate_status nus_x86_64_reschedule_gate_init(nus_x86_64_reschedule_gate *gate);
nus_x86_64_reschedule_gate_status nus_x86_64_reschedule_gate_request(nus_x86_64_reschedule_gate *gate);
/* Returns pending=1 exactly once per coalesced request batch; writes 0/1. */
nus_x86_64_reschedule_gate_status nus_x86_64_reschedule_gate_consume(nus_x86_64_reschedule_gate *gate,uint32_t *pending);
#ifdef __cplusplus
}
#endif
#endif
