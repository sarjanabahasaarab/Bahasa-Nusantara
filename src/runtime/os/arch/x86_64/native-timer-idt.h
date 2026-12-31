/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_TIMER_IDT_H
#define NUSANTARA_X86_64_NATIVE_TIMER_IDT_H
#include <stdint.h>
#include "native-idt.h"
#ifdef __cplusplus
extern "C" {
#endif
/*
 * Add the BSP timer entry to an initialized, not-yet-installed native IDT.
 * The handler must be a mapped canonical kernel text address. This function
 * only builds the descriptor; the platform remains responsible for LIDT,
 * interrupt-controller setup, and enabling IRQ0.
 */
int nus_x86_64_native_timer_idt_configure(
    nus_x86_64_native_idt *idt,
    uint64_t timer_irq0_handler);
#ifdef __cplusplus
}
#endif
#endif
