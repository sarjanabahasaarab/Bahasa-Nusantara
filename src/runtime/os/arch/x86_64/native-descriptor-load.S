/* SPDX-License-Identifier: Apache-2.0 */
.text
.code64
.p2align 4
.globl nus_x86_64_arch_load_gdt
.type nus_x86_64_arch_load_gdt,@function
nus_x86_64_arch_load_gdt:
    /* SysV: RDI=context, RSI=GDT base, RDX=limit. CPL0 only. */
    subq $16, %rsp
    movw %dx, (%rsp)
    movq %rsi, 2(%rsp)
    lgdt (%rsp)
    /* Reload CS with the kernel code selector from the newly loaded GDT. */
    pushq $0x08
    leaq .Lnus_gdt_reloaded(%rip), %rax
    pushq %rax
    lretq
.Lnus_gdt_reloaded:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    addq $16, %rsp
    xorl %eax, %eax
    ret
.size nus_x86_64_arch_load_gdt, .-nus_x86_64_arch_load_gdt

.p2align 4
.globl nus_x86_64_arch_load_task_register
.type nus_x86_64_arch_load_task_register,@function
nus_x86_64_arch_load_task_register:
    /* SysV: RSI=selector. The selector must name an available 64-bit TSS. */
    movw %si, %ax
    ltr %ax
    xorl %eax, %eax
    ret
.size nus_x86_64_arch_load_task_register, .-nus_x86_64_arch_load_task_register

.p2align 4
.globl nus_x86_64_arch_load_idt
.type nus_x86_64_arch_load_idt,@function
nus_x86_64_arch_load_idt:
    /* SysV: RSI=IDT base, RDX=limit. CPL0 only. */
    subq $16, %rsp
    movw %dx, (%rsp)
    movq %rsi, 2(%rsp)
    lidt (%rsp)
    addq $16, %rsp
    xorl %eax, %eax
    ret
.size nus_x86_64_arch_load_idt, .-nus_x86_64_arch_load_idt
.section .note.GNU-stack,"",@progbits
