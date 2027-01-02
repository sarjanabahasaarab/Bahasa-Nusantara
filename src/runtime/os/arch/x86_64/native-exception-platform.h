/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_EXCEPTION_PLATFORM_H
#define NUSANTARA_X86_64_NATIVE_EXCEPTION_PLATFORM_H
#include <stdint.h>
#include "native-exception-bridge.h"
#include "native-exception-idt.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_x86_64_exception_platform_config {
    nus_x86_64_native_gdt_tss *gdt_tss;
    nus_x86_64_native_idt *idt;
    const nus_x86_64_exception_bridge_ops *bridge_ops;
    const uint64_t *handler_addresses; /* 32 stable, mapped ISR stub addresses */
    const uint8_t *ist_by_vector;       /* 32 explicit IST indices, 0..7 */
    uint64_t rsp0_top;
    uint64_t ist_top[7];                /* index 0 is IST1; zero means unused */
} nus_x86_64_exception_platform_config;

/*
 * BSP-only one-shot activation. Caller must have mapped and pinned all
 * descriptor tables, handlers and stacks. The bridge resolver must already
 * resolve a valid per-CPU dispatcher for the BSP. AP activation is separate.
 *
 * Order: validate -> prepare TSS stacks -> configure exception gates ->
 * load GDT/TR -> publish bridge -> load IDT. A failure after bridge publication
 * is terminal for this boot attempt; callers must fail-stop, not retry.
 */
int nus_x86_64_exception_platform_activate(
    const nus_x86_64_exception_platform_config *config);

#ifdef __cplusplus
}
#endif
#endif
