/* SPDX-License-Identifier: Apache-2.0
 * Phase 152: live FDT-to-PMM initialization in the ARM64 kernel entry.
 */
.section .text.boot.header, "ax"
.balign 8
.global _image_start
_image_start:
 b _start
 .word 0
 .quad 0x00080000
 .quad _image_end - _image_start
 .quad 0
 .quad 0
 .quad 0
 .quad 0
 .word 0x644d5241
 .word 0
 .org 0x800
.global _start
.type _start, %function
_start:
 /* Initialize PL011 before the exception-level transition so a missing
  * later boot sentinel can be localized to the earliest entry path. */
 movz x9, #0x0900, lsl #16
 str wzr, [x9, #0x30]
 mov w10, #13
 str w10, [x9, #0x24]
 mov w10, #1
 str w10, [x9, #0x28]
 mov w10, #0x70
 str w10, [x9, #0x2c]
 mov w10, #0x101
 str w10, [x9, #0x30]
 adrp x10, arm64_entry_message
 add x10, x10, :lo12:arm64_entry_message
arm64_entry_message_next:
 ldrb w11, [x10], #1
 cbz w11, arm64_entry_message_done
arm64_entry_wait_tx:
 ldr w12, [x9, #0x18]
 tbnz w12, #5, arm64_entry_wait_tx
 str w11, [x9]
 b arm64_entry_message_next
arm64_entry_message_done:
 msr daifset, #0xf
 mrs x20, CurrentEL
 cmp x20, #0x8
 b.eq arm64_enter_el1
 cmp x20, #0x4
 b.eq arm64_el1_entry
 b arm64_halt
arm64_enter_el1:
 mov x1, #0x80000000
 msr hcr_el2, x1
 mov x1, #0x3c5
 msr spsr_el2, x1
 adr x1, arm64_el1_entry
 msr elr_el2, x1
 isb
 eret
arm64_el1_entry:
 msr daifset, #0xf
 mov x19, x0
 adrp x0, arm64_el1_message
 add x0, x0, :lo12:arm64_el1_message
 bl arm64_uart_puts_early
 adrp x1, arm64_stack_top
 add x1, x1, :lo12:arm64_stack_top
 mov sp, x1
 adrp x0, arm64_stack_message
 add x0, x0, :lo12:arm64_stack_message
 bl arm64_uart_puts_early
 adrp x1, _bss_start
 add x1, x1, :lo12:_bss_start
 adrp x2, _bss_end
 add x2, x2, :lo12:_bss_end
arm64_clear_bss:
 cmp x1, x2
 b.hs arm64_bss_cleared
 str xzr, [x1], #8
 b arm64_clear_bss
/* Early serial helper: leaf routine, no stack or global data required. */
arm64_uart_puts_early:
 movz x2, #0x0900, lsl #16
arm64_uart_early_next:
 ldrb w1, [x0], #1
 cbz w1, arm64_uart_early_done
arm64_uart_early_wait_tx:
 ldr w3, [x2, #0x18]
 tbnz w3, #5, arm64_uart_early_wait_tx
 str w1, [x2]
 b arm64_uart_early_next
arm64_uart_early_done:
 ret

arm64_bss_cleared:
 adrp x0, arm64_bss_message
 add x0, x0, :lo12:arm64_bss_message
 bl arm64_uart_puts_early
 movz x2, #0x0900, lsl #16
 mov w3, wzr
 str w3, [x2, #0x30]
 mov w3, #13
 str w3, [x2, #0x24]
 mov w3, #1
 str w3, [x2, #0x28]
 mov w3, #0x70
 str w3, [x2, #0x2c]
 mov w3, #0x101
 str w3, [x2, #0x30]
 mov x0, x19
 bl nusantara_arm64_boot_main
 cbnz w0, arm64_boot_fail
 adrp x0, arm64_boot_ok_message
 add x0, x0, :lo12:arm64_boot_ok_message
 b arm64_uart_puts
arm64_boot_fail:
 adrp x0, arm64_boot_fail_message
 add x0, x0, :lo12:arm64_boot_fail_message
arm64_uart_puts:
 movz x2, #0x0900, lsl #16
arm64_uart_next:
 ldrb w1, [x0], #1
 cbz w1, arm64_boot_halt
arm64_uart_wait_tx:
 ldr w3, [x2, #0x18]
 tbnz w3, #5, arm64_uart_wait_tx
 str w1, [x2]
 b arm64_uart_next
arm64_boot_halt:
 ldr w3, [x2, #0x18]
 tbnz w3, #3, arm64_boot_halt
 dsb sy
arm64_halt:
 wfe
 b arm64_halt
.size _start, . - _start
.section .rodata, "a"
.balign 4
arm64_el1_message: .asciz "NUSANTARA_ARM64_EL1_REACHED\r\n"
arm64_stack_message: .asciz "NUSANTARA_ARM64_STACK_READY\r\n"
arm64_bss_message: .asciz "NUSANTARA_ARM64_BSS_CLEAR_DONE\r\n"
arm64_entry_message: .asciz "NUSANTARA_ARM64_ENTRY_REACHED\r\n"
arm64_boot_ok_message: .asciz "NUSANTARA_ARM64_BOOT_OK\r\n"
arm64_boot_fail_message: .asciz "NUSANTARA_ARM64_BOOT_FAIL\r\n"
.section .bss.stack, "aw", %nobits
.balign 16
.global arm64_stack_bottom
arm64_stack_bottom:
 .skip 16384
.global arm64_stack_top
arm64_stack_top:
