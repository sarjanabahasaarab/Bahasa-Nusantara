/* SPDX-License-Identifier: Apache-2.0 */
#include "native-idt.h"
static void idt_zero(void *destination,uint64_t bytes) {
 uint8_t *out=(uint8_t *)destination;uint64_t i;
 for(i=0u;i<bytes;i++)out[i]=0u;
}
static void idt_copy(void *destination,const void *source,uint64_t bytes) {
 uint8_t *out=(uint8_t *)destination;const uint8_t *in=(const uint8_t *)source;uint64_t i;
 for(i=0u;i<bytes;i++)out[i]=in[i];
}
static int canonical_kernel(uint64_t p) {
 return p>=UINT64_C(0xffff800000000000);
}
static int valid_range(const nus_x86_64_idt_ops *ops,uint64_t address,
 uint64_t bytes,uint8_t executable) {
 uint64_t last;
 if(bytes==0u||address>UINT64_MAX-(bytes-1u))return 0;
 last=address+bytes-1u;
 if(canonical_kernel(address))return canonical_kernel(last);
 return ops&&ops->validate_kernel_range&&
  ops->validate_kernel_range(ops->context,address,bytes,executable)==1;
}
int nus_x86_64_native_idt_init(nus_x86_64_native_idt *idt,
 const nus_x86_64_idt_ops *ops,uint64_t address) {
 if(idt==0||idt->initialized!=0u||ops==0||ops->load_idt==0||
    !valid_range(ops,address,NUS_X86_64_IDT_BYTES,0u)||(address&15u)!=0u)return -1;
 idt_zero(idt->gates,sizeof(idt->gates));
 idt->ops=ops;idt->table_address=address;idt->installed_limit=(uint16_t)(NUS_X86_64_IDT_BYTES-1u);
 idt->initialized=1u;idt->installed=0u;return 0;
}
int nus_x86_64_native_idt_attach(nus_x86_64_native_idt *idt,
 const nus_x86_64_idt_ops *ops,uint64_t address,
 const nus_x86_64_idt_gate *existing_gates) {
 if(idt==0||idt->initialized!=0u||ops==0||ops->load_idt==0||existing_gates==0||
    !valid_range(ops,address,NUS_X86_64_IDT_BYTES,0u)||(address&15u)!=0u)return -1;
 idt_copy(idt->gates,existing_gates,sizeof(idt->gates));
 idt->ops=ops;idt->table_address=address;
 idt->installed_limit=(uint16_t)(NUS_X86_64_IDT_BYTES-1u);
 idt->initialized=1u;idt->installed=0u;
 return 0;
}
int nus_x86_64_native_idt_set_gate(nus_x86_64_native_idt *idt,uint16_t vector,
 uint64_t handler,uint16_t selector,uint8_t ist,uint8_t type,uint8_t dpl) {
 nus_x86_64_idt_gate *g;
 if(idt==0||idt->initialized==0u||idt->installed!=0u||vector>=NUS_X86_64_IDT_VECTOR_COUNT||
  !valid_range(idt->ops,handler,1u,1u)||selector!=NUS_X86_64_IDT_KERNEL_CODE_SELECTOR||
  ist>7u||dpl>3u||(type!=NUS_X86_64_IDT_INTERRUPT_GATE&&type!=NUS_X86_64_IDT_TRAP_GATE))return -1;
 g=&idt->gates[vector];
 g->offset_low=(uint16_t)handler;g->selector=selector;g->ist=ist;
 g->type_attributes=(uint8_t)(0x80u|(uint8_t)(dpl<<5)|type);
 g->offset_middle=(uint16_t)(handler>>16);
 g->offset_high=(uint32_t)(handler>>32);g->reserved=0u;return 0;
}
int nus_x86_64_native_idt_get_gate(const nus_x86_64_native_idt *idt,
 uint16_t vector,nus_x86_64_idt_gate *out) {
 if(idt==0||out==0||idt->initialized==0u||vector>=NUS_X86_64_IDT_VECTOR_COUNT)return -1;
 *out=idt->gates[vector];return 0;
}
int nus_x86_64_native_idt_install(nus_x86_64_native_idt *idt) {
 if(idt==0||idt->initialized==0u||idt->ops==0)return -1;
 if(idt->ops->load_idt(idt->ops->context,idt->table_address,idt->installed_limit)!=0)return -1;
 idt->installed=1u;return 0;
}
