#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/arch/x86_64/native-idt.h"
typedef struct fixture {unsigned calls;uint64_t base;uint16_t limit;} fixture;
static int load(void*c,uint64_t b,uint16_t l){fixture*f=c;f->calls++;f->base=b;f->limit=l;return 0;}
int main(void){
 fixture f={0};nus_x86_64_idt_ops o={&f,load,0};nus_x86_64_native_idt idt;nus_x86_64_idt_gate g;
 memset(&idt,0,sizeof(idt));
 assert(sizeof(nus_x86_64_idt_gate)==16u);
 assert(nus_x86_64_native_idt_init(&idt,&o,UINT64_C(0xffff800000100000))==0);
 assert(nus_x86_64_native_idt_init(&idt,&o,UINT64_C(0xffff800000110000))!=0);
 assert(nus_x86_64_native_idt_set_gate(&idt,14,UINT64_C(0xffff800000200123),8,0,14,0)==0);
 assert(nus_x86_64_native_idt_get_gate(&idt,14,&g)==0);
 assert(g.selector==8u&&g.ist==0u&&g.type_attributes==0x8eu);
 assert(g.offset_low==0x0123u&&g.offset_middle==0x0020u&&g.offset_high==0xffff8000u);
 assert(nus_x86_64_native_idt_set_gate(&idt,8,UINT64_C(0xffff800000200000),8,1,14,0)==0);
 assert(nus_x86_64_native_idt_set_gate(&idt,256,UINT64_C(0xffff800000200000),8,0,14,0)!=0);
 assert(nus_x86_64_native_idt_set_gate(&idt,13,0x400000u,8,0,14,0)!=0);
 assert(nus_x86_64_native_idt_set_gate(&idt,13,UINT64_C(0xffff800000200000),8,8,14,0)!=0);
 assert(nus_x86_64_native_idt_set_gate(&idt,13,UINT64_C(0xffff800000200000),8,0,14,4)!=0);
 assert(nus_x86_64_native_idt_init(&idt,&o,UINT64_C(0xfffffffffffff000))!=0);
 assert(nus_x86_64_native_idt_install(&idt)==0);
 assert(f.calls==1u&&f.base==idt.table_address&&f.limit==4095u&&idt.installed);
 assert(nus_x86_64_native_idt_init(&idt,&o,UINT64_C(0xffff800000120000))!=0);
 assert(nus_x86_64_native_idt_set_gate(&idt,15,UINT64_C(0xffff800000200000),8,0,14,0)!=0);
 assert(nus_x86_64_native_idt_get_gate(&idt,14,&g)==0);
 assert(g.offset_low==0x0123u&&g.offset_middle==0x0020u&&g.offset_high==0xffff8000u);
 return 0;
}
