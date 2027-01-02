/* SPDX-License-Identifier: Apache-2.0 */
#include "native-exception-platform.h"

static int valid_kernel_stack(uint64_t p) {
    return p >= UINT64_C(0xffff800000000000) && (p & 15u) == 0u;
}

int nus_x86_64_exception_platform_activate(
    const nus_x86_64_exception_platform_config *c) {
    uint8_t used_ist[8] = {0u};
    uint16_t vector;
    uint8_t ist;

    if (c == 0 || c->gdt_tss == 0 || c->idt == 0 ||
        c->bridge_ops == 0 || c->handler_addresses == 0 ||
        c->ist_by_vector == 0 || !valid_kernel_stack(c->rsp0_top) ||
        c->gdt_tss->initialized != 1u || c->gdt_tss->installed != 0u ||
        c->idt->initialized != 1u || c->idt->installed != 0u ||
        c->idt->ops == 0 || c->idt->ops->load_idt == 0) return -1;

    /*
     * Preflight the one-shot global bridge and current BSP dispatcher before
     * mutating TSS/IDT state or executing LGDT. BSP boot code serializes this
     * operation and must not race another bridge publisher.
     */
    if (nus_x86_64_exception_bridge_can_install(c->bridge_ops) != 0)
        return -2;

    /* Validate the complete stack/IST plan before mutating either table. */
    for (vector = 0u; vector < NUS_X86_64_EXCEPTION_GATE_COUNT; ++vector) {
        ist = c->ist_by_vector[vector];
        if (ist > 7u) return -3;
        if (ist != 0u) used_ist[ist] = 1u;
    }
    for (ist = 1u; ist <= 7u; ++ist) {
        if (used_ist[ist] != 0u && !valid_kernel_stack(c->ist_top[ist - 1u]))
            return -4;
    }

    if (nus_x86_64_native_gdt_tss_set_rsp0(c->gdt_tss, c->rsp0_top) != 0)
        return -5;
    for (ist = 1u; ist <= 7u; ++ist) {
        if (used_ist[ist] != 0u &&
            nus_x86_64_native_gdt_tss_set_ist(
                c->gdt_tss, ist, c->ist_top[ist - 1u]) != 0) return -6;
    }
    if (nus_x86_64_native_exception_idt_configure(
            c->idt, c->handler_addresses, c->ist_by_vector) != 0) return -7;
    if (nus_x86_64_native_gdt_tss_install(c->gdt_tss) != 0) return -8;

    /* Bridge preflight has succeeded; publish before LIDT. */
    if (nus_x86_64_exception_bridge_install(c->bridge_ops) != 0) return -9;
    if (nus_x86_64_native_idt_install(c->idt) != 0) return -10;
    return 0;
}
