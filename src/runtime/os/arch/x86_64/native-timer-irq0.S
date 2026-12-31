/* SPDX-License-Identifier: Apache-2.0 */
.text
.code64
.p2align 4
.globl nus_x86_64_timer_irq0_stub
.type nus_x86_64_timer_irq0_stub,@function
nus_x86_64_timer_irq0_stub:
    pushq $0
    pushq $32
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp,%r12
    movq %r12,%rdi
    cld
    andq $-16,%rsp
    call nus_x86_64_timer_irq_dispatch
    movq %r12,%rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdi
    popq %rsi
    popq %rbp
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16,%rsp
    iretq
.size nus_x86_64_timer_irq0_stub,.-nus_x86_64_timer_irq0_stub
.section .note.GNU-stack,"",@progbits
