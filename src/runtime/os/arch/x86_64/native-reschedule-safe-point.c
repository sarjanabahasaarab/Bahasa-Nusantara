/* SPDX-License-Identifier: Apache-2.0 */
#include "native-reschedule-safe-point.h"
nus_x86_64_safe_point_status nus_x86_64_reschedule_safe_point(
 nus_x86_64_reschedule_gate *gate,
 nus_x86_64_safe_point_dispatch_fn dispatch,
 void *dispatch_context) {
 uint32_t pending=0u;
 if(!gate||!dispatch)return NUS_X86_64_SAFE_POINT_INVALID_ARGUMENT;
 if(nus_x86_64_reschedule_gate_consume(gate,&pending)!=NUS_X86_64_RESCHEDULE_GATE_OK)
  return NUS_X86_64_SAFE_POINT_GATE_FAILURE;
 if(pending==0u)return NUS_X86_64_SAFE_POINT_NO_REQUEST;
 if(dispatch(dispatch_context)==0)
  return NUS_X86_64_SAFE_POINT_DISPATCHED;
 /* Preserve the request if the dispatcher could not complete the handoff. */
 if(nus_x86_64_reschedule_gate_request(gate)!=NUS_X86_64_RESCHEDULE_GATE_OK)
  return NUS_X86_64_SAFE_POINT_GATE_FAILURE;
 return NUS_X86_64_SAFE_POINT_DISPATCH_FAILED;
}
