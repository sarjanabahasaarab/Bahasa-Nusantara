/* SPDX-License-Identifier: Apache-2.0 */
.section .text.nusantara_arm64_secondary_entry,"ax"
.align 4
.global nusantara_arm64_secondary_entry
.type nusantara_arm64_secondary_entry, %function
nusantara_arm64_secondary_entry:
#if defined(NUSANTARA_ARM64_SMP_ENTRY_DIAGNOSTIC)
    /* Test-only UART breadcrumb: proves PSCI reached the physical entry. */
    movz    x9, #0x0900, lsl #16
    .macro UART_DIAG_CHAR value
        mov     w10, #\value
.Luart_wait\@:
        ldr     w11, [x9, #0x18]
        tbnz    w11, #5, .Luart_wait\@
        str     w10, [x9]
    .endm
    UART_DIAG_CHAR 78
    UART_DIAG_CHAR 85
    UART_DIAG_CHAR 83
    UART_DIAG_CHAR 65
    UART_DIAG_CHAR 78
    UART_DIAG_CHAR 84
    UART_DIAG_CHAR 65
    UART_DIAG_CHAR 82
    UART_DIAG_CHAR 65
    UART_DIAG_CHAR 95
    UART_DIAG_CHAR 83
    UART_DIAG_CHAR 77
    UART_DIAG_CHAR 80
    UART_DIAG_CHAR 95
    UART_DIAG_CHAR 69
    UART_DIAG_CHAR 78
    UART_DIAG_CHAR 84
    UART_DIAG_CHAR 82
    UART_DIAG_CHAR 89
    UART_DIAG_CHAR 95
    UART_DIAG_CHAR 82
    UART_DIAG_CHAR 69
    UART_DIAG_CHAR 65
    UART_DIAG_CHAR 67
    UART_DIAG_CHAR 72
    UART_DIAG_CHAR 69
    UART_DIAG_CHAR 68
    UART_DIAG_CHAR 13
    UART_DIAG_CHAR 10
#endif
    /* x0 is the PSCI context_id, pointing to a prepared handoff descriptor. */
    cbz     x0, .Lsecondary_halt
    /* C descriptor validation requires cache-line alignment (64 bytes).
     * Check it before the first memory access through the firmware context. */
    tst     x0, #63
    b.ne    .Lsecondary_halt
    mov     x19, x0
    ldr     x1, [x19, #24]       /* offsetof(stack_top), asserted in C */
    cbz     x1, .Lsecondary_halt
    tst     x1, #15
    b.ne    .Lsecondary_halt
    mov     sp, x1
    mov     x0, x19
    bl      nusantara_arm64_secondary_bootstrap
.Lsecondary_halt:
    wfe
    b       .Lsecondary_halt
.size nusantara_arm64_secondary_entry, .-nusantara_arm64_secondary_entry
