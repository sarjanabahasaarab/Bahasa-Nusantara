/* SPDX-License-Identifier: Apache-2.0 */
#include "native-exception-idt.h"

static int kernel_text_address(uint64_t address) {
    return address >= UINT64_C(0xffff800000000000);
}

int nus_x86_64_native_exception_idt_configure(
    nus_x86_64_native_idt *idt,
    const uint64_t handlers[NUS_X86_64_EXCEPTION_GATE_COUNT],
    const uint8_t ist_by_vector[NUS_X86_64_EXCEPTION_GATE_COUNT]) {
    uint16_t vector;
    if (idt == 0 || idt->initialized == 0u || handlers == 0 ||
        ist_by_vector == 0 || idt->installed != 0u) return -1;

    /* Preflight the complete batch before mutating any IDT entry. */
    for (vector = 0u; vector < NUS_X86_64_EXCEPTION_GATE_COUNT; ++vector) {
        if (!kernel_text_address(handlers[vector]) ||
            ist_by_vector[vector] > 7u) return -1;
    }

    for (vector = 0u; vector < NUS_X86_64_EXCEPTION_GATE_COUNT; ++vector) {
        const uint8_t user_callable =
            (uint8_t)(vector == NUS_X86_64_EXCEPTION_BREAKPOINT_VECTOR ||
                      vector == NUS_X86_64_EXCEPTION_OVERFLOW_VECTOR);
        const uint8_t gate_type = user_callable
            ? NUS_X86_64_IDT_TRAP_GATE : NUS_X86_64_IDT_INTERRUPT_GATE;
        const uint8_t dpl = user_callable ? 3u : 0u;
        if (nus_x86_64_native_idt_set_gate(
                idt, vector, handlers[vector],
                NUS_X86_64_IDT_KERNEL_CODE_SELECTOR,
                ist_by_vector[vector], gate_type, dpl) != 0) return -1;
    }
    return 0;
}
