/* SPDX-License-Identifier: Apache-2.0 */
.section .text.nusantara_arm64_secondary_entry,"ax"
.align 4
.global nusantara_arm64_secondary_entry
.type nusantara_arm64_secondary_entry, %function
nusantara_arm64_secondary_entry:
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
