/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_IDT_H
#define NUSANTARA_X86_64_NATIVE_IDT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_IDT_VECTOR_COUNT 256u
#define NUS_X86_64_IDT_BYTES 4096u
#define NUS_X86_64_IDT_KERNEL_CODE_SELECTOR 0x08u
#define NUS_X86_64_IDT_INTERRUPT_GATE 0x0eu
#define NUS_X86_64_IDT_TRAP_GATE 0x0fu
typedef struct nus_x86_64_idt_gate {
 uint16_t offset_low,selector;
 uint8_t ist,type_attributes;
 uint16_t offset_middle;
 uint32_t offset_high,reserved;
} nus_x86_64_idt_gate;
typedef struct nus_x86_64_idtr {uint16_t limit;uint64_t base;} nus_x86_64_idtr;
typedef struct nus_x86_64_idt_ops {
 void *context;
 int (*load_idt)(void *,uint64_t,uint16_t);
 /* Optional explicit proof for low identity-mapped bootstrap ranges. */
 int (*validate_kernel_range)(void *,uint64_t,uint64_t,uint8_t);
} nus_x86_64_idt_ops;
typedef struct nus_x86_64_native_idt {
 nus_x86_64_idt_gate gates[NUS_X86_64_IDT_VECTOR_COUNT];
 const nus_x86_64_idt_ops *ops;
 uint64_t table_address;
 uint16_t installed_limit;
 uint8_t initialized,installed;
} nus_x86_64_native_idt;
int nus_x86_64_native_idt_init(nus_x86_64_native_idt *,const nus_x86_64_idt_ops *,uint64_t);
/* Attach metadata to a caller-owned existing 256-entry gate table without clearing it. */
int nus_x86_64_native_idt_attach(nus_x86_64_native_idt *,const nus_x86_64_idt_ops *,uint64_t,const nus_x86_64_idt_gate *);
int nus_x86_64_native_idt_set_gate(nus_x86_64_native_idt *,uint16_t,uint64_t,uint16_t,uint8_t,uint8_t,uint8_t);
int nus_x86_64_native_idt_get_gate(const nus_x86_64_native_idt *,uint16_t,nus_x86_64_idt_gate *);
int nus_x86_64_native_idt_install(nus_x86_64_native_idt *);
#ifdef __cplusplus
}
#endif
#endif
