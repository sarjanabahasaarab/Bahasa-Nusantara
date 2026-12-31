/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-legacy-timer-platform.h"
static int disabled(void *context){return *(int *)context;}
static int load_idt(void *context,uint64_t base,uint16_t limit){
 unsigned *calls=(unsigned *)context;(void)base;(void)limit;++*calls;return 0;
}
int main(void){
 nus_x86_64_legacy_timer_platform p; nus_x86_64_native_idt idt;
 nus_x86_64_reschedule_gate gate; nus_x86_64_idt_ops ops;
 int off=0;unsigned loads=0u;
 memset(&p,0,sizeof(p));memset(&idt,0,sizeof(idt));
 assert(nus_x86_64_reschedule_gate_init(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 ops.context=&loads;ops.load_idt=load_idt;
 assert(nus_x86_64_legacy_timer_platform_start(&p,&idt,&gate,100u,&ops,
  UINT64_C(0xffff800000100000),disabled,&off)==-2);
 off=1;
 /* Hardware port I/O is privileged; this test only verifies the guard rejects
    invalid preconditions before touching any hardware. */
 p.reserved=1u;
 assert(nus_x86_64_legacy_timer_platform_start(&p,&idt,&gate,100u,&ops,
  UINT64_C(0xffff800000100000),disabled,&off)==-1);
 assert(loads==0u);
 return 0;
}
