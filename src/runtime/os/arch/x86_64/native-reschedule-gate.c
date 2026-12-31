/* SPDX-License-Identifier: Apache-2.0 */
#include "native-reschedule-gate.h"
nus_x86_64_reschedule_gate_status nus_x86_64_reschedule_gate_init(nus_x86_64_reschedule_gate *gate) {
 if(!gate)return NUS_X86_64_RESCHEDULE_GATE_INVALID_ARGUMENT;
 gate->pending=0u;gate->reserved=0u;
 return NUS_X86_64_RESCHEDULE_GATE_OK;
}
nus_x86_64_reschedule_gate_status nus_x86_64_reschedule_gate_request(nus_x86_64_reschedule_gate *gate) {
 if(!gate)return NUS_X86_64_RESCHEDULE_GATE_INVALID_ARGUMENT;
 if(gate->reserved!=0u||gate->pending>1u)return NUS_X86_64_RESCHEDULE_GATE_INVALID_STATE;
 gate->pending=1u;
 return NUS_X86_64_RESCHEDULE_GATE_OK;
}
nus_x86_64_reschedule_gate_status nus_x86_64_reschedule_gate_consume(nus_x86_64_reschedule_gate *gate,uint32_t *pending) {
 if(!gate||!pending)return NUS_X86_64_RESCHEDULE_GATE_INVALID_ARGUMENT;
 if(gate->reserved!=0u||gate->pending>1u)return NUS_X86_64_RESCHEDULE_GATE_INVALID_STATE;
 *pending=gate->pending;
 gate->pending=0u;
 return NUS_X86_64_RESCHEDULE_GATE_OK;
}
