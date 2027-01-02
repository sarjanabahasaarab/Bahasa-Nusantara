/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_EXCEPTION_BRIDGE_H
#define NUSANTARA_X86_64_NATIVE_EXCEPTION_BRIDGE_H
#include "native-exception-dispatcher.h"
#ifdef __cplusplus
extern "C" {
#endif
/*
 * Install once during BSP initialization, before enabling exceptions or
 * starting APs. resolve_current must return the dispatcher belonging to the
 * executing CPU (never a shared mutable dispatcher).
 * fatal is required to stop the current CPU and must not return.
 */
typedef struct nus_x86_64_exception_bridge_ops {
    void *context;
    nus_x86_64_exception_dispatcher *(*resolve_current)(void *);
    void (*fatal)(void *, const nus_x86_64_exception_frame *,
                  nus_x86_64_exception_disposition);
} nus_x86_64_exception_bridge_ops;
/* BSP-only preflight. Does not publish callbacks or mutate bridge state. */
int nus_x86_64_exception_bridge_can_install(
    const nus_x86_64_exception_bridge_ops *ops);
int nus_x86_64_exception_bridge_install(
    const nus_x86_64_exception_bridge_ops *ops);
/* Exact symbol referenced by native-isr-stubs.S. */
void nus_x86_64_exception_dispatch(nus_x86_64_exception_frame *frame);
#ifdef __cplusplus
}
#endif
#endif
