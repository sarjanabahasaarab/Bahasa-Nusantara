/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-reschedule-safe-point.h"
#include <assert.h>
#include <stdint.h>
typedef struct fake_dispatch { unsigned calls; int fail; } fake_dispatch;
static int dispatch(void *opaque) {
 fake_dispatch *state=(fake_dispatch *)opaque;
 ++state->calls;
 return state->fail?-1:0;
}
int main(void) {
 nus_x86_64_reschedule_gate gate;
 fake_dispatch state={0u,0};
 assert(nus_x86_64_reschedule_gate_init(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(nus_x86_64_reschedule_safe_point(&gate,dispatch,&state)==NUS_X86_64_SAFE_POINT_NO_REQUEST);
 assert(state.calls==0u);
 assert(nus_x86_64_reschedule_gate_request(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(nus_x86_64_reschedule_safe_point(&gate,dispatch,&state)==NUS_X86_64_SAFE_POINT_DISPATCHED);
 assert(state.calls==1u&&gate.pending==0u);
 state.fail=1;
 assert(nus_x86_64_reschedule_gate_request(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(nus_x86_64_reschedule_safe_point(&gate,dispatch,&state)==NUS_X86_64_SAFE_POINT_DISPATCH_FAILED);
 assert(state.calls==2u&&gate.pending==1u);
 state.fail=0;
 assert(nus_x86_64_reschedule_safe_point(&gate,dispatch,&state)==NUS_X86_64_SAFE_POINT_DISPATCHED);
 assert(state.calls==3u&&gate.pending==0u);
 assert(nus_x86_64_reschedule_safe_point(0,dispatch,&state)==NUS_X86_64_SAFE_POINT_INVALID_ARGUMENT);
 assert(nus_x86_64_reschedule_safe_point(&gate,0,&state)==NUS_X86_64_SAFE_POINT_INVALID_ARGUMENT);
 gate.reserved=1u;
 assert(nus_x86_64_reschedule_safe_point(&gate,dispatch,&state)==NUS_X86_64_SAFE_POINT_GATE_FAILURE);
 assert(state.calls==3u);
 return 0;
}
