/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/arch/x86_64/native-exception-idt.h"

typedef struct fixture { unsigned loads; } fixture;
static int load_idt(void *context, uint64_t base, uint16_t limit) {
    fixture *f = (fixture *)context;
    assert(base == UINT64_C(0xffff800000100000));
    assert(limit == 4095u);
    f->loads++;
    return 0;
}

int main(void) {
    fixture f = {0u};
    nus_x86_64_idt_ops ops = {&f, load_idt, 0};
    nus_x86_64_native_idt idt;
    uint64_t handlers[NUS_X86_64_EXCEPTION_GATE_COUNT];
    uint8_t ist[NUS_X86_64_EXCEPTION_GATE_COUNT];
    nus_x86_64_idt_gate gate;
    nus_x86_64_idt_gate before_invalid;
    unsigned i;

    memset(&idt, 0, sizeof(idt));
    for (i = 0u; i < NUS_X86_64_EXCEPTION_GATE_COUNT; ++i) {
        handlers[i] = UINT64_C(0xffff800000200000) + (uint64_t)i * 16u;
        ist[i] = 0u;
    }
    ist[2] = 2u;
    ist[8] = 1u;
    ist[18] = 3u;

    assert(nus_x86_64_native_idt_init(
        &idt, &ops, UINT64_C(0xffff800000100000)) == 0);
    assert(nus_x86_64_native_exception_idt_configure(&idt, handlers, ist) == 0);
    assert(nus_x86_64_native_idt_get_gate(&idt, 2u, &gate) == 0);
    assert(gate.ist == 2u && gate.selector == 0x08u);
    assert((gate.type_attributes & 0x60u) == 0u);
    assert(nus_x86_64_native_idt_get_gate(&idt, 3u, &gate) == 0);
    assert((gate.type_attributes & 0x60u) == 0x60u);
    assert((gate.type_attributes & 0x0fu) == NUS_X86_64_IDT_TRAP_GATE);
    assert(nus_x86_64_native_idt_get_gate(&idt, 4u, &gate) == 0);
    assert((gate.type_attributes & 0x60u) == 0x60u);
    assert(nus_x86_64_native_idt_get_gate(&idt, 14u, &gate) == 0);
    assert(gate.ist == 0u && (gate.type_attributes & 0x60u) == 0u);

    /* Invalid input must not partially overwrite the existing table. */
    assert(nus_x86_64_native_idt_get_gate(&idt, 17u, &before_invalid) == 0);
    handlers[17] = UINT64_C(0x1234);
    assert(nus_x86_64_native_exception_idt_configure(&idt, handlers, ist) == -1);
    assert(nus_x86_64_native_idt_get_gate(&idt, 17u, &gate) == 0);
    assert(memcmp(&gate, &before_invalid, sizeof(gate)) == 0);
    handlers[17] = UINT64_C(0xffff800000200110);
    ist[17] = 8u;
    assert(nus_x86_64_native_exception_idt_configure(&idt, handlers, ist) == -1);
    assert(nus_x86_64_native_idt_install(&idt) == 0);
    assert(f.loads == 1u);
    assert(nus_x86_64_native_exception_idt_configure(&idt, handlers, ist) == -1);
    return 0;
}
