/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_GDT_TSS_H
#define NUSANTARA_X86_64_NATIVE_GDT_TSS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_GDT_BYTES 56u
#define NUS_X86_64_TSS_BYTES 104u
#define NUS_X86_64_KERNEL_CODE_SELECTOR 0x08u
#define NUS_X86_64_KERNEL_DATA_SELECTOR 0x10u
#define NUS_X86_64_USER_DATA_SELECTOR 0x1bu
#define NUS_X86_64_USER_CODE_SELECTOR 0x23u
#define NUS_X86_64_TSS_SELECTOR 0x28u
#define NUS_X86_64_GDT_TSS_NOT_INSTALLED 0u
#define NUS_X86_64_GDT_TSS_INSTALLED 1u
/* An architecture load callback failed; CPU descriptor state is uncertain. */
#define NUS_X86_64_GDT_TSS_PARTIAL_INSTALL 2u
/* Intel SDM TSS64 layout is byte-packed: RSP0 begins at byte offset 4. */
#pragma pack(push, 1)
typedef struct nus_x86_64_tss64 {
 uint32_t reserved0;
 uint64_t rsp0,rsp1,rsp2,reserved1;
 uint64_t ist1,ist2,ist3,ist4,ist5,ist6,ist7;
 uint64_t reserved2;
 uint16_t reserved3,iomap_base;
} nus_x86_64_tss64;
#pragma pack(pop)
typedef struct nus_x86_64_gdt_tss_ops {
 void *context;
 /* A nonzero result does not guarantee that the CPU instruction had no effect. */
 int (*load_gdt)(void *,uint64_t,uint16_t);
 int (*load_task_register)(void *,uint16_t);
} nus_x86_64_gdt_tss_ops;
typedef struct nus_x86_64_native_gdt_tss {
 uint64_t gdt[7],gdt_address,tss_address;
 nus_x86_64_tss64 tss;
 const nus_x86_64_gdt_tss_ops *ops;
 uint8_t initialized,installed;
} nus_x86_64_native_gdt_tss;
int nus_x86_64_native_gdt_tss_init(nus_x86_64_native_gdt_tss *,const nus_x86_64_gdt_tss_ops *,uint64_t,uint64_t);
int nus_x86_64_native_gdt_tss_set_rsp0(nus_x86_64_native_gdt_tss *,uint64_t);
int nus_x86_64_native_gdt_tss_set_ist(nus_x86_64_native_gdt_tss *,uint8_t,uint64_t);
int nus_x86_64_native_gdt_tss_install(nus_x86_64_native_gdt_tss *);
#ifdef __cplusplus
}
#endif
#endif
