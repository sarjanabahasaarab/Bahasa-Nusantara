/* SPDX-License-Identifier: Apache-2.0 */
#include "native-descriptor-load.h"

extern int nus_x86_64_arch_load_gdt(void *, uint64_t, uint16_t);
extern int nus_x86_64_arch_load_task_register(void *, uint16_t);
extern int nus_x86_64_arch_load_idt(void *, uint64_t, uint16_t);

static const nus_x86_64_gdt_tss_ops gdt_ops = {
    0, nus_x86_64_arch_load_gdt, nus_x86_64_arch_load_task_register
};
static const nus_x86_64_idt_ops idt_ops = {
    0, nus_x86_64_arch_load_idt, 0
};

const nus_x86_64_gdt_tss_ops *nus_x86_64_native_arch_gdt_tss_ops(void) {
    return &gdt_ops;
}
const nus_x86_64_idt_ops *nus_x86_64_native_arch_idt_ops(void) {
    return &idt_ops;
}
