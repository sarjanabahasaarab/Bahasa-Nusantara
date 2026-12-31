/* SPDX-License-Identifier: Apache-2.0 */
.text
.p2align 4
.globl nus_x86_64_context_switch
.type nus_x86_64_context_switch,@function
nus_x86_64_context_switch:
    testq %rdi, %rdi
    jz .Linvalid
    testq %rsi, %rsi
    jz .Linvalid
    cmpq %rdi, %rsi
    je .Linvalid
    movq %rsp, 0(%rdi)
    movq %rbx, 8(%rdi)
    movq %rbp, 16(%rdi)
    movq %r12, 24(%rdi)
    movq %r13, 32(%rdi)
    movq %r14, 40(%rdi)
    movq %r15, 48(%rdi)
    movq 8(%rsi), %rbx
    movq 16(%rsi), %rbp
    movq 24(%rsi), %r12
    movq 32(%rsi), %r13
    movq 40(%rsi), %r14
    movq 48(%rsi), %r15
    movq 0(%rsi), %rsp
    ret
.Linvalid:
    ret
.size nus_x86_64_context_switch, .-nus_x86_64_context_switch
.section .note.GNU-stack,"",@progbits
