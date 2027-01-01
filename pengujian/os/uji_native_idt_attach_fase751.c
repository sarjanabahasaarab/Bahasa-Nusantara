/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-idt.h"
typedef struct fixture {unsigned loads;uint64_t base;uint16_t limit;} fixture;
static int load_idt(void *context,uint64_t base,uint16_t limit) {
 fixture *f=(fixture *)context;++f->loads;f->base=base;f->limit=limit;return 0;
}
int main(void) {
 nus_x86_64_native_idt idt;
 nus_x86_64_idt_gate existing[NUS_X86_64_IDT_VECTOR_COUNT];
 nus_x86_64_idt_gate gate;
 fixture f={0u,0u,0u};
 nus_x86_64_idt_ops ops={&f,load_idt,0};
 const uint64_t idt_address=UINT64_C(0xffff80000021a000);
 const uint64_t exception_handler=UINT64_C(0xffff800000123450);
 const uint64_t timer_handler=UINT64_C(0xffff800000234560);
 memset(&idt,0,sizeof(idt));memset(existing,0,sizeof(existing));
 existing[14].offset_low=(uint16_t)exception_handler;
 existing[14].selector=NUS_X86_64_IDT_KERNEL_CODE_SELECTOR;
 existing[14].ist=1u;existing[14].type_attributes=0x8eu;
 existing[14].offset_middle=(uint16_t)(exception_handler>>16);
 existing[14].offset_high=(uint32_t)(exception_handler>>32);
 assert(nus_x86_64_native_idt_attach(&idt,&ops,idt_address,existing)==0);
 assert(nus_x86_64_native_idt_get_gate(&idt,14u,&gate)==0);
 assert(memcmp(&gate,&existing[14],sizeof(gate))==0);
 assert(nus_x86_64_native_idt_set_gate(&idt,32u,timer_handler,
  NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,0u,NUS_X86_64_IDT_INTERRUPT_GATE,0u)==0);
 assert(nus_x86_64_native_idt_get_gate(&idt,14u,&gate)==0);
 assert(memcmp(&gate,&existing[14],sizeof(gate))==0);
 assert(nus_x86_64_native_idt_install(&idt)==0);
 assert(f.loads==1u&&f.base==idt_address&&f.limit==NUS_X86_64_IDT_BYTES-1u);
 assert(nus_x86_64_native_idt_attach(&idt,&ops,idt_address,existing)!=0);
 assert(nus_x86_64_native_idt_set_gate(&idt,33u,timer_handler,
  NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,0u,NUS_X86_64_IDT_INTERRUPT_GATE,0u)!=0);
 return 0;
}
