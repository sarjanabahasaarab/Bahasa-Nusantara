/* SPDX-License-Identifier: Apache-2.0 */
.section .text.boot.header, "ax"
.balign 8
.global _image_start
_image_start:
    b       _start
    .word   0
    .quad   0x00080000
    .quad   _image_end - _image_start
    .quad   0
    .quad   0
    .quad   0
    .quad   0
    .word   0x644d5241
    .word   0
    .org    0x800
.global _start
.type _start, %function
_start:
    msr     daifset, #0xf
    mrs     x20, CurrentEL
    cmp     x20, #0x8
    b.eq    .Lenter_el1
    cmp     x20, #0x4
    b.eq    .Lel1
    b       .Lhalt
.Lenter_el1:
    mov     x1, #0x80000000
    msr     hcr_el2, x1
    mov     x1, #0x3c5
    msr     spsr_el2, x1
    adr     x1, .Lel1
    msr     elr_el2, x1
    isb
    eret
.Lel1:
    msr     daifset, #0xf
    /* Initialize QEMU virt PL011 before C emits boot evidence. */
    movz    x9, #0x0900, lsl #16
    str     wzr, [x9, #0x30]
    mov     w10, #13
    str     w10, [x9, #0x24]
    mov     w10, #1
    str     w10, [x9, #0x28]
    mov     w10, #0x70
    str     w10, [x9, #0x2c]
    mov     w10, #0x101
    str     w10, [x9, #0x30]
    adrp    x1, primary_stack_top
    add     x1, x1, :lo12:primary_stack_top
    mov     sp, x1
    adrp    x1, __bss_start
    add     x1, x1, :lo12:__bss_start
    adrp    x2, __bss_end
    add     x2, x2, :lo12:__bss_end
.Lclear_bss:
    cmp     x1, x2
    b.hs    .Lbss_done
    stp     xzr, xzr, [x1], #16
    b       .Lclear_bss
.Lbss_done:
    bl      nusantara_phase524_main
.Lhalt:
    msr     daifset, #0xf
1:
    wfe
    b       1b
.size _start, . - _start

.section .bss.stack, "aw", %nobits
.balign 16
primary_stack_bottom:
    .skip   16384
.global primary_stack_top
primary_stack_top:
.section .note.GNU-stack,"",%progbits
