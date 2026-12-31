/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_TIMER_IRQ_H
#define NUSANTARA_X86_64_NATIVE_TIMER_IRQ_H
#include <stdint.h>
#include "native-reschedule-gate.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_TIMER_IRQ_VECTOR 32u
typedef struct nus_x86_64_timer_irq_frame {
 uint64_t r15,r14,r13,r12,r11,r10,r9,r8;
 uint64_t rdi,rsi,rbp,rdx,rcx,rbx,rax;
 uint64_t vector,error_code,rip,cs,rflags,rsp,ss;
} nus_x86_64_timer_irq_frame;
typedef struct nus_x86_64_timer_irq_ops {
 void *context;
 void (*end_of_interrupt)(void *);
} nus_x86_64_timer_irq_ops;
typedef struct nus_x86_64_timer_irq {
 const nus_x86_64_timer_irq_ops *ops;
 nus_x86_64_reschedule_gate *reschedule_gate;
 uint64_t ticks;
 uint64_t eoi_count;
 uint32_t initialized;
 uint32_t reserved;
} nus_x86_64_timer_irq;
/* Install once before enabling IRQ0. Gate is CPU-local and must outlive IRQs. */
int nus_x86_64_timer_irq_init(nus_x86_64_timer_irq *timer,
 const nus_x86_64_timer_irq_ops *ops,
 nus_x86_64_reschedule_gate *reschedule_gate);
/* C target called by native-timer-irq0.S. Must not context-switch. */
void nus_x86_64_timer_irq_dispatch(nus_x86_64_timer_irq_frame *frame);
#ifdef __cplusplus
}
#endif
#endif
