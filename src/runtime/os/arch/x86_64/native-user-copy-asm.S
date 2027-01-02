/* SPDX-License-Identifier: Apache-2.0 */
.text
.code64
.p2align 4
.globl nus_x86_64_copy_bytes_from_user_asm
.type nus_x86_64_copy_bytes_from_user_asm,@function
nus_x86_64_copy_bytes_from_user_asm:
    /* SysV: RDI=kernel destination, RSI=user source, RDX=length. */
    movq %rdx, %rcx
    cld
.globl nus_x86_64_copy_from_user_fault_ip
nus_x86_64_copy_from_user_fault_ip:
    rep movsb
    xorl %eax, %eax
    ret
.globl nus_x86_64_copy_from_user_fixup_ip
nus_x86_64_copy_from_user_fixup_ip:
    movl $-1, %eax
    ret
.size nus_x86_64_copy_bytes_from_user_asm, .-nus_x86_64_copy_bytes_from_user_asm

.p2align 4
.globl nus_x86_64_copy_bytes_to_user_asm
.type nus_x86_64_copy_bytes_to_user_asm,@function
nus_x86_64_copy_bytes_to_user_asm:
    /* SysV: RDI=user destination, RSI=kernel source, RDX=length. */
    movq %rdx, %rcx
    cld
.globl nus_x86_64_copy_to_user_fault_ip
nus_x86_64_copy_to_user_fault_ip:
    rep movsb
    xorl %eax, %eax
    ret
.globl nus_x86_64_copy_to_user_fixup_ip
nus_x86_64_copy_to_user_fixup_ip:
    movl $-1, %eax
    ret
.size nus_x86_64_copy_bytes_to_user_asm, .-nus_x86_64_copy_bytes_to_user_asm
.section .note.GNU-stack,"",@progbits
