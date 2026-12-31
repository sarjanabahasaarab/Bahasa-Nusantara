/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-idt.h"
typedef struct fixture {unsigned loads;uint64_t base;uint16_t limit;} fixture;
static int validate(void *context,uint64_t address,uint64_t bytes,uint8_t executable) {
 (void)context;
 if(address==UINT64_C(0x0021a000)&&bytes==NUS_X86_64_IDT_BYTES&&executable==0u)return 1;
 if(address>=UINT64_C(0x00100000)&&address<UINT64_C(0x00200000)&&bytes==1u&&executable==1u)return 1;
 return 0;
}
static int load_idt(void *context,uint64_t base,uint16_t limit) {
 fixture *f=(fixture *)context;++f->loads;f->base=base;f->limit=limit;return 0;
}
int main(void) {
 nus_x86_64_native_idt idt; nus_x86_64_idt_gate gate;
 fixture f={0u,0u,0u};
 nus_x86_64_idt_ops ops={&f,load_idt,validate};
 memset(&idt,0,sizeof(idt));
 assert(nus_x86_64_native_idt_init(&idt,&ops,UINT64_C(0x0021a000))==0);
 assert(nus_x86_64_native_idt_set_gate(&idt,32u,UINT64_C(0x00123450),
  NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,0u,NUS_X86_64_IDT_INTERRUPT_GATE,0u)==0);
 assert(nus_x86_64_native_idt_set_gate(&idt,33u,UINT64_C(0x00300000),
  NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,0u,NUS_X86_64_IDT_INTERRUPT_GATE,0u)!=0);
 assert(nus_x86_64_native_idt_install(&idt)==0);
 assert(f.loads==1u&&f.base==UINT64_C(0x0021a000)&&f.limit==4095u);
 assert(nus_x86_64_native_idt_get_gate(&idt,32u,&gate)==0);
 assert(gate.offset_low==0x3450u&&gate.offset_middle==0x0012u&&gate.offset_high==0u);
 /* No validator means low bootstrap addresses are rejected, not guessed mapped. */
 memset(&idt,0,sizeof(idt));
 { nus_x86_64_idt_ops strict={&f,load_idt,0};
   assert(nus_x86_64_native_idt_init(&idt,&strict,UINT64_C(0x0021a000))!=0);
 }
 return 0;
}
