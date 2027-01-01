/* SPDX-License-Identifier: Apache-2.0 */
#include "native-timer-idt.h"
#include "native-timer-irq.h"
int nus_x86_64_native_timer_idt_configure(
    nus_x86_64_native_idt *idt,
    uint64_t timer_irq0_handler) {
    if (idt == 0 || idt->initialized != 1u || idt->installed != 0u ||
        idt->ops == 0 || idt->ops->load_idt == 0) return -1;
    return nus_x86_64_native_idt_set_gate(
        idt,
        NUS_X86_64_TIMER_IRQ_VECTOR,
        timer_irq0_handler,
        NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,
        0u,
        NUS_X86_64_IDT_INTERRUPT_GATE,
        0u);
}
