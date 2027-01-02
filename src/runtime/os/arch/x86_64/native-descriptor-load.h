/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_DESCRIPTOR_LOAD_H
#define NUSANTARA_X86_64_NATIVE_DESCRIPTOR_LOAD_H
#include "native-gdt-tss.h"
#include "native-idt.h"
#ifdef __cplusplus
extern "C" {
#endif
/*
 * Privileged CPL0 operations. Use only after descriptor storage and all
 * referenced stacks/handlers are mapped and stable. These callbacks do not
 * allocate or validate the memory ranges supplied by the caller.
 */
const nus_x86_64_gdt_tss_ops *nus_x86_64_native_arch_gdt_tss_ops(void);
const nus_x86_64_idt_ops *nus_x86_64_native_arch_idt_ops(void);
#ifdef __cplusplus
}
#endif
#endif
