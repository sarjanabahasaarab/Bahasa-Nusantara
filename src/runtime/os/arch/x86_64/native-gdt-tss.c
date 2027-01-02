/* SPDX-License-Identifier: Apache-2.0 */
#include "native-gdt-tss.h"
static int kernel_pointer(uint64_t p) {
 return p>=UINT64_C(0xffff800000000000) && (p&15u)==0u;
}
static void put_tss_descriptor(uint64_t *g,uint64_t base) {
 uint64_t low=UINT64_C(0x0000890000000067);
 low|=(base&UINT64_C(0xffff))<<16;
 low|=((base>>16)&UINT64_C(0xff))<<32;
 low|=((base>>24)&UINT64_C(0xff))<<56;
 g[5]=low;g[6]=(base>>32)&UINT64_C(0xffffffff);
}
int nus_x86_64_native_gdt_tss_init(nus_x86_64_native_gdt_tss *s,
 const nus_x86_64_gdt_tss_ops *ops,uint64_t ga,uint64_t ta) {
 if(s==0||s->initialized!=0u||ops==0||ops->load_gdt==0||ops->load_task_register==0||
  !kernel_pointer(ga)||!kernel_pointer(ta))return -1;
 s->ops=ops;s->gdt_address=ga;s->tss_address=ta;
 s->gdt[0]=0u;s->gdt[1]=UINT64_C(0x00af9a000000ffff);
 s->gdt[2]=UINT64_C(0x00cf92000000ffff);
 s->gdt[3]=UINT64_C(0x00cff2000000ffff);
 s->gdt[4]=UINT64_C(0x00affa000000ffff);
 s->tss=(nus_x86_64_tss64){0};s->tss.iomap_base=(uint16_t)NUS_X86_64_TSS_BYTES;
 put_tss_descriptor(s->gdt,ta);s->initialized=1u;s->installed=NUS_X86_64_GDT_TSS_NOT_INSTALLED;return 0;
}
int nus_x86_64_native_gdt_tss_set_rsp0(nus_x86_64_native_gdt_tss *s,uint64_t p) {
 if(s==0||s->initialized==0u||!kernel_pointer(p))return -1;
 /* RSP0 remains mutable after install for scheduler context handoff. */
 s->tss.rsp0=p;return 0;
}
int nus_x86_64_native_gdt_tss_set_ist(nus_x86_64_native_gdt_tss *s,uint8_t n,uint64_t p) {
 uint64_t *slot;
 if(s==0||s->initialized==0u||s->installed!=NUS_X86_64_GDT_TSS_NOT_INSTALLED||n<1u||n>7u||
  (p!=0u&&!kernel_pointer(p)))return -1;
 switch(n){case 1:slot=&s->tss.ist1;break;case 2:slot=&s->tss.ist2;break;
 case 3:slot=&s->tss.ist3;break;case 4:slot=&s->tss.ist4;break;
 case 5:slot=&s->tss.ist5;break;case 6:slot=&s->tss.ist6;break;
 default:slot=&s->tss.ist7;break;}
 *slot=p;return 0;
}
int nus_x86_64_native_gdt_tss_install(nus_x86_64_native_gdt_tss *s) {
 if(s==0||s->initialized==0u||s->installed!=NUS_X86_64_GDT_TSS_NOT_INSTALLED||
    s->ops==0||s->tss.rsp0==0u)return -1;
 /*
  * A failing architecture callback cannot prove that the instruction had no
  * side effect. Poison the object on either LGDT or LTR failure: CPU descriptor
  * state is uncertain and retrying could activate an inconsistent GDT/TSS.
  */
 if(s->ops->load_gdt(s->ops->context,s->gdt_address,(uint16_t)(NUS_X86_64_GDT_BYTES-1u))!=0) {
  s->installed=NUS_X86_64_GDT_TSS_PARTIAL_INSTALL;
  return -1;
 }
 if(s->ops->load_task_register(s->ops->context,(uint16_t)NUS_X86_64_TSS_SELECTOR)!=0) {
  s->installed=NUS_X86_64_GDT_TSS_PARTIAL_INSTALL;
  return -1;
 }
 s->installed=NUS_X86_64_GDT_TSS_INSTALLED;return 0;
}
