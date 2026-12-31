/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-context-switch.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
_Static_assert(sizeof(nus_x86_64_kernel_context)==56u,"context ABI size");
_Static_assert(offsetof(nus_x86_64_kernel_context,rsp)==0u,"RSP offset");
_Static_assert(offsetof(nus_x86_64_kernel_context,rbx)==8u,"RBX offset");
_Static_assert(offsetof(nus_x86_64_kernel_context,r15)==48u,"R15 offset");
static nus_x86_64_kernel_context main_context;
static nus_x86_64_kernel_context worker_context;
static unsigned char worker_stack[16384] __attribute__((aligned(16)));
static volatile unsigned worker_stage;
static void worker_entry(void) {
 worker_stage=1u;
 nus_x86_64_context_switch(&worker_context,&main_context);
 worker_stage=2u;
 nus_x86_64_context_switch(&worker_context,&main_context);
 assert(0 && "worker resumed after terminal handoff");
}
int main(void) {
 uintptr_t top=((uintptr_t)worker_stack+sizeof(worker_stack))&~(uintptr_t)15u;
 uintptr_t initial_rsp=top-16u;
 uint64_t *return_slot=(uint64_t *)initial_rsp;
 memset(&main_context,0,sizeof(main_context));
 memset(&worker_context,0,sizeof(worker_context));
 *return_slot=(uint64_t)(uintptr_t)worker_entry;
 worker_context.rsp=(uint64_t)initial_rsp;
 assert((worker_context.rsp&15u)==0u);
 assert(worker_stage==0u);
 nus_x86_64_context_switch(&main_context,&worker_context);
 assert(worker_stage==1u);
 nus_x86_64_context_switch(&main_context,&worker_context);
 assert(worker_stage==2u);
 assert(main_context.rsp!=0u&&worker_context.rsp!=0u);
 return 0;
}
