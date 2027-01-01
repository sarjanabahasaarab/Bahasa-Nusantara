/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "native-timer-idt.h"
#include "native-timer-irq.h"
typedef struct fixture { unsigned calls; uint64_t base; uint16_t limit; } fixture;
static int load_idt(void *context,uint64_t base,uint16_t limit) {
    fixture *f=(fixture *)context;
    ++f->calls;f->base=base;f->limit=limit;return 0;
}
int main(void) {
    fixture f={0u,0u,0u};
    nus_x86_64_idt_ops ops={&f,load_idt,0};
    nus_x86_64_native_idt idt;
    nus_x86_64_idt_gate gate;
    const uint64_t handler=UINT64_C(0xffff800000123450);
    assert(nus_x86_64_native_idt_init(&idt,&ops,UINT64_C(0xffff800000100000))==0);
    assert(nus_x86_64_native_timer_idt_configure(&idt,handler)==0);
    assert(nus_x86_64_native_idt_get_gate(&idt,NUS_X86_64_TIMER_IRQ_VECTOR,&gate)==0);
    assert(gate.selector==NUS_X86_64_IDT_KERNEL_CODE_SELECTOR);
    assert(gate.ist==0u);
    assert(gate.type_attributes==(uint8_t)(0x80u|NUS_X86_64_IDT_INTERRUPT_GATE));
    assert(gate.offset_low==(uint16_t)handler);
    assert(gate.offset_middle==(uint16_t)(handler>>16));
    assert(gate.offset_high==(uint32_t)(handler>>32));
    assert(nus_x86_64_native_idt_install(&idt)==0);
    assert(f.calls==1u&&f.base==UINT64_C(0xffff800000100000));
    assert(f.limit==NUS_X86_64_IDT_BYTES-1u);
    assert(nus_x86_64_native_timer_idt_configure(&idt,handler)!=0);
    assert(nus_x86_64_native_idt_get_gate(&idt,NUS_X86_64_TIMER_IRQ_VECTOR,&gate)==0);
    assert(gate.offset_low==(uint16_t)handler);
    return 0;
}
