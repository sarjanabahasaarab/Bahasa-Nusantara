/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_EXCEPTION_IDT_H
#define NUSANTARA_X86_64_NATIVE_EXCEPTION_IDT_H
#include <stdint.h>
#include "native-idt.h"
#ifdef __cplusplus
extern "C" {
#endif

#define NUS_X86_64_EXCEPTION_GATE_COUNT 32u
#define NUS_X86_64_EXCEPTION_BREAKPOINT_VECTOR 3u
#define NUS_X86_64_EXCEPTION_OVERFLOW_VECTOR 4u

/*
 * Populate exception gates 0..31 from a pre-resolved, immutable handler table.
 * ist_by_vector is explicit: the caller must configure matching TSS IST stacks
 * before loading this IDT. This function does not execute LIDT.
 */
int nus_x86_64_native_exception_idt_configure(
    nus_x86_64_native_idt *idt,
    const uint64_t handlers[NUS_X86_64_EXCEPTION_GATE_COUNT],
    const uint8_t ist_by_vector[NUS_X86_64_EXCEPTION_GATE_COUNT]);

#ifdef __cplusplus
}
#endif
#endif
