/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_EXCEPTION_ROUTER_H
#define NUSANTARA_ARM64_EXCEPTION_ROUTER_H
#include "exception.h"

typedef nusantara_arm64_exception_frame_t *(*nusantara_arm64_exception_return_fn)(
    void *context, nusantara_arm64_exception_frame_t *selected_frame);

typedef struct nusantara_arm64_exception_router {
    nusantara_arm64_exception_handler_fn irq_handler;
    void *irq_context;
    nusantara_arm64_exception_handler_fn syscall_handler;
    void *syscall_context;
    nusantara_arm64_exception_return_fn exception_return;
    void *exception_return_context;
    uint8_t initialized;
} nusantara_arm64_exception_router_t;

/*
 * Prepare a zero-initialized CPU-local router exactly once, without changing
 * the global exception handler. Callback/context fields are immutable after
 * publication and must outlive all dispatches through this router.
 */
int nusantara_arm64_exception_router_prepare(
    nusantara_arm64_exception_router_t *router,
    nusantara_arm64_exception_handler_fn irq_handler, void *irq_context,
    nusantara_arm64_exception_handler_fn syscall_handler, void *syscall_context);

/*
 * Install a CPU-local exception-return hook during serialized CPU setup,
 * before the CPU is marked READY. Bind it at most once. It may choose a
 * different saved frame;
 * it must not perform a context switch or return to privileged assembly itself.
 */
int nusantara_arm64_exception_router_bind_return_hook(
    nusantara_arm64_exception_router_t *router,
    nusantara_arm64_exception_return_fn hook, void *hook_context);

/*
 * Install one architectural trampoline. Each exception resolves the ready
 * CPU through TPIDR_EL1 and dispatches only through that CPU's router.
 * Missing or invalid per-CPU state fails closed (returns NULL).
 */
int nusantara_arm64_exception_router_enable_percpu_dispatch(void);

/*
 * Legacy single-core compatibility initializer. Installs this router directly
 * as the global handler; do not combine with per-CPU dispatch mode.
 */
int nusantara_arm64_exception_router_init(
    nusantara_arm64_exception_router_t *router,
    nusantara_arm64_exception_handler_fn irq_handler, void *irq_context,
    nusantara_arm64_exception_handler_fn syscall_handler, void *syscall_context);

nusantara_arm64_exception_frame_t *nusantara_arm64_exception_router_dispatch(
    void *context, nusantara_arm64_exception_frame_t *frame);
#endif
