/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "native-syscall-gs-dispatch-bridge.h"
int main(void) {
 nus_x86_64_syscall_cpu_local_t state;
 nus_x86_64_gs_cpu_local_abi_t abi;
 nus_x86_64_syscall_result result;
 assert(nus_x86_64_syscall_cpu_local_init(&state,0u,
  UINT64_C(0xffff800000100000))==NUS_X86_64_SYSCALL_CPU_OK);
 assert(nus_x86_64_gs_cpu_local_init(&abi,
  UINT64_C(0xffff800000100000),0u,&state)==NUS_X86_64_GS_CPU_LOCAL_OK);
 assert(nus_x86_64_syscall_gs_dispatch_bridge(&abi,0,0,0,0,0,
  0x700000u,0x401000u,0x202u,2u,0u,0u,&result)==
  NUS_X86_64_GS_BRIDGE_INVALID_ARGUMENT);
 assert(state.phase==NUS_X86_64_SYSCALL_CPU_IDLE);
 assert(nus_x86_64_syscall_gs_dispatch_bridge(&abi,0,0,0,0,0,
  0x700000u,0x401000u,0x202u,2u,0u,0u,0)==
  NUS_X86_64_GS_BRIDGE_INVALID_ARGUMENT);
 assert(state.phase==NUS_X86_64_SYSCALL_CPU_IDLE);
 return 0;
}
