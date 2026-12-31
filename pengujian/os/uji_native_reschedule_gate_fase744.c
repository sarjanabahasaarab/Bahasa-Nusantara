/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-reschedule-gate.h"
#include <assert.h>
#include <stdint.h>
int main(void) {
 nus_x86_64_reschedule_gate gate;
 uint32_t pending=99u;
 assert(nus_x86_64_reschedule_gate_init(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(gate.pending==0u&&gate.reserved==0u);
 assert(nus_x86_64_reschedule_gate_consume(&gate,&pending)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(pending==0u);
 assert(nus_x86_64_reschedule_gate_request(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(nus_x86_64_reschedule_gate_request(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(nus_x86_64_reschedule_gate_consume(&gate,&pending)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(pending==1u&&gate.pending==0u);
 assert(nus_x86_64_reschedule_gate_consume(&gate,&pending)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(pending==0u);
 gate.pending=2u;
 assert(nus_x86_64_reschedule_gate_request(&gate)==NUS_X86_64_RESCHEDULE_GATE_INVALID_STATE);
 assert(nus_x86_64_reschedule_gate_consume(&gate,&pending)==NUS_X86_64_RESCHEDULE_GATE_INVALID_STATE);
 assert(nus_x86_64_reschedule_gate_init(0)==NUS_X86_64_RESCHEDULE_GATE_INVALID_ARGUMENT);
 assert(nus_x86_64_reschedule_gate_request(0)==NUS_X86_64_RESCHEDULE_GATE_INVALID_ARGUMENT);
 assert(nus_x86_64_reschedule_gate_consume(&gate,0)==NUS_X86_64_RESCHEDULE_GATE_INVALID_ARGUMENT);
 return 0;
}
