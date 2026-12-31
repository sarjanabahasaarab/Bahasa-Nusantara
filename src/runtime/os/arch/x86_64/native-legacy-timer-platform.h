/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_LEGACY_TIMER_PLATFORM_H
#define NUSANTARA_X86_64_NATIVE_LEGACY_TIMER_PLATFORM_H
#include <stdint.h>
#include "native-idt.h"
#include "native-pic8259.h"
#include "native-pit8254.h"
#include "native-reschedule-gate.h"
#include "native-timer-irq.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef int (*nus_x86_64_interrupts_disabled_fn)(void *context);
typedef struct nus_x86_64_legacy_timer_io_ops {
 void *context;
 int (*read8)(void *,uint16_t,uint8_t *);
 int (*write8)(void *,uint16_t,uint8_t);
 void (*io_wait)(void *);
} nus_x86_64_legacy_timer_io_ops;
typedef struct nus_x86_64_legacy_timer_platform {
 nus_x86_64_native_idt *idt;
 nus_x86_64_pic8259 pic;
 nus_x86_64_pit8254 pit;
 nus_x86_64_reschedule_gate *reschedule_gate;
 nus_x86_64_timer_irq timer_irq;
 nus_x86_64_pic8259_ops pic_ops;
 nus_x86_64_pit8254_ops pit_ops;
 nus_x86_64_timer_irq_ops timer_ops;
 const nus_x86_64_legacy_timer_io_ops *io_ops;
 void *context;
 nus_x86_64_interrupts_disabled_fn interrupts_disabled;
 uint32_t initialized;
 uint32_t reserved;
} nus_x86_64_legacy_timer_platform;
/*
 * Caller must zero-initialize the platform and preinitialize/populate the IDT,
 * including all exception gates. This routine preserves those gates. Call with
 * local interrupts disabled and valid GDT/TSS and kernel interrupt stack.
 * Installs vector 32,
 * programs PIT channel 0, then unmasks IRQ0 as the final operation.
 */
/* Injectable I/O variant for deterministic platform integration tests. */
int nus_x86_64_legacy_timer_platform_start_with_io(
 nus_x86_64_legacy_timer_platform *platform,
 nus_x86_64_native_idt *idt,
 nus_x86_64_reschedule_gate *gate,
 uint32_t frequency_hz,
 nus_x86_64_interrupts_disabled_fn interrupts_disabled,
 const nus_x86_64_legacy_timer_io_ops *io_ops,
 uint64_t timer_irq0_handler,
 void *context);
int nus_x86_64_legacy_timer_platform_start(
 nus_x86_64_legacy_timer_platform *platform,
 nus_x86_64_native_idt *idt,
 nus_x86_64_reschedule_gate *gate,
 uint32_t frequency_hz,
 nus_x86_64_interrupts_disabled_fn interrupts_disabled,
 void *context);
#ifdef __cplusplus
}
#endif
#endif
