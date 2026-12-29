/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Phase 701: x86-64 exception entry stubs.
 *
 * Contract: CPU error-code exceptions push the hardware error code. Stubs for
 * all other vectors synthesize a zero error code. Every entry then presents
 * the dispatcher with the same stack layout. The platform must provide
 * nus_x86_64_exception_dispatch() and install the exported vector table.
 */
.text
.code64
.p2align 4

.macro NUS_ISR_NOERR number
.globl nus_x86_64_isr_\number
.type nus_x86_64_isr_\number,@function
nus_x86_64_isr_\number:
    pushq $0
    pushq $\number
    jmp nus_x86_64_isr_common
.size nus_x86_64_isr_\number, .-nus_x86_64_isr_\number
.endm

.macro NUS_ISR_ERR number
.globl nus_x86_64_isr_\number
.type nus_x86_64_isr_\number,@function
nus_x86_64_isr_\number:
    /* CPU already pushed the error code. */
    pushq $\number
    jmp nus_x86_64_isr_common
.size nus_x86_64_isr_\number, .-nus_x86_64_isr_\number
.endm

/* Architectural exception vectors 0..31. */
NUS_ISR_NOERR 0
NUS_ISR_NOERR 1
NUS_ISR_NOERR 2
NUS_ISR_NOERR 3
NUS_ISR_NOERR 4
NUS_ISR_NOERR 5
NUS_ISR_NOERR 6
NUS_ISR_NOERR 7
NUS_ISR_ERR   8
NUS_ISR_NOERR 9
NUS_ISR_ERR   10
NUS_ISR_ERR   11
NUS_ISR_ERR   12
NUS_ISR_ERR   13
NUS_ISR_ERR   14
NUS_ISR_NOERR 15
NUS_ISR_NOERR 16
NUS_ISR_ERR   17
NUS_ISR_NOERR 18
NUS_ISR_NOERR 19
NUS_ISR_NOERR 20
NUS_ISR_ERR   21
NUS_ISR_NOERR 22
NUS_ISR_NOERR 23
NUS_ISR_NOERR 24
NUS_ISR_NOERR 25
NUS_ISR_NOERR 26
NUS_ISR_NOERR 27
NUS_ISR_NOERR 28
NUS_ISR_ERR   29
NUS_ISR_ERR   30
NUS_ISR_NOERR 31

.p2align 4
.globl nus_x86_64_isr_common
.type nus_x86_64_isr_common,@function
nus_x86_64_isr_common:
    /* Preserve all general-purpose registers before using scratch state. */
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

    /* r12 is callee-saved by the SysV AMD64 ABI; retain the exact frame base. */
    movq %rsp, %r12
    movq %r12, %rdi
    andq $-16, %rsp
    call nus_x86_64_exception_dispatch
    movq %r12, %rsp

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
    addq $16, %rsp             /* vector + normalized error code */
    iretq
.size nus_x86_64_isr_common, .-nus_x86_64_isr_common

.section .rodata
.p2align 3
.globl nus_x86_64_exception_stub_table
.type nus_x86_64_exception_stub_table,@object
nus_x86_64_exception_stub_table:
.globl nus_x86_64_exception_stub_table
.type nus_x86_64_exception_stub_table,@object
nus_x86_64_exception_stub_table:
    .quad nus_x86_64_isr_0
    .quad nus_x86_64_isr_1
    .quad nus_x86_64_isr_2
    .quad nus_x86_64_isr_3
    .quad nus_x86_64_isr_4
    .quad nus_x86_64_isr_5
    .quad nus_x86_64_isr_6
    .quad nus_x86_64_isr_7
    .quad nus_x86_64_isr_8
    .quad nus_x86_64_isr_9
    .quad nus_x86_64_isr_10
    .quad nus_x86_64_isr_11
    .quad nus_x86_64_isr_12
    .quad nus_x86_64_isr_13
    .quad nus_x86_64_isr_14
    .quad nus_x86_64_isr_15
    .quad nus_x86_64_isr_16
    .quad nus_x86_64_isr_17
    .quad nus_x86_64_isr_18
    .quad nus_x86_64_isr_19
    .quad nus_x86_64_isr_20
    .quad nus_x86_64_isr_21
    .quad nus_x86_64_isr_22
    .quad nus_x86_64_isr_23
    .quad nus_x86_64_isr_24
    .quad nus_x86_64_isr_25
    .quad nus_x86_64_isr_26
    .quad nus_x86_64_isr_27
    .quad nus_x86_64_isr_28
    .quad nus_x86_64_isr_29
    .quad nus_x86_64_isr_30
    .quad nus_x86_64_isr_31
.size nus_x86_64_exception_stub_table, .-nus_x86_64_exception_stub_table

.section .note.GNU-stack,"",@progbits
