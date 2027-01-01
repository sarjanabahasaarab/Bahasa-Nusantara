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
 nus_x86_64_idt_gate before,after;
 int off=0;unsigned loads=0u;
 memset(&p,0,sizeof(p));memset(&idt,0,sizeof(idt));
 assert(nus_x86_64_reschedule_gate_init(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 ops.context=&loads;ops.load_idt=load_idt;ops.validate_kernel_range=0;
 assert(nus_x86_64_native_idt_init(&idt,&ops,UINT64_C(0xffff800000100000))==0);
 assert(nus_x86_64_native_idt_set_gate(&idt,14u,UINT64_C(0xffff800000123450),
  NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,0u,NUS_X86_64_IDT_INTERRUPT_GATE,0u)==0);
 assert(nus_x86_64_native_idt_get_gate(&idt,14u,&before)==0);
 assert(nus_x86_64_legacy_timer_platform_start(&p,&idt,&gate,100u,
  disabled,&off)==-2);
 off=1;
 /* The reserved-state guard must reject before touching privileged I/O. */
 p.reserved=1u;
 assert(nus_x86_64_legacy_timer_platform_start(&p,&idt,&gate,100u,
  disabled,&off)==-1);
 assert(nus_x86_64_native_idt_get_gate(&idt,14u,&after)==0);
 assert(memcmp(&before,&after,sizeof(before))==0);
 assert(loads==0u&&idt.installed==0u);
 return 0;
}
