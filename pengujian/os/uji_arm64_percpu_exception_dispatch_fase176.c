/* SPDX-License-Identifier: Apache-2.0 */
#include "exception-router.h"
#include "percpu.h"
#include <stdio.h>

typedef struct probe { unsigned irq; unsigned svc; uintptr_t marker; } probe_t;

static nusantara_arm64_exception_frame_t *irq_handler(
    void *context, nusantara_arm64_exception_frame_t *frame)
{
    probe_t *p = (probe_t *)context;
    ++p->irq;
    frame->x[0] = p->marker;
    return frame;
}
static nusantara_arm64_exception_frame_t *svc_handler(
    void *context, nusantara_arm64_exception_frame_t *frame)
{
    probe_t *p = (probe_t *)context;
    ++p->svc;
    frame->x[0] = p->marker + 100u;
    return frame;
}
static int fail(const char *message)
{
    fprintf(stderr, "Phase 176 ARM64 per-CPU exception dispatch: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    static nusantara_arm64_percpu_t cpu0;
    static nusantara_arm64_percpu_t cpu1;
    static nusantara_arm64_exception_router_t router0;
    static nusantara_arm64_exception_router_t router1;
    static probe_t probe0 = {0u, 0u, 10u};
    static probe_t probe1 = {0u, 0u, 20u};
    _Alignas(16) static unsigned char stack0[256];
    _Alignas(16) static unsigned char stack1[256];
    _Alignas(16) static nusantara_arm64_exception_frame_t frame;
    int irq_context0, irq_context1, svc_context0, svc_context1;

    if (!nusantara_arm64_exception_router_prepare(
            &router0, irq_handler, &probe0, svc_handler, &probe0) ||
        !nusantara_arm64_exception_router_prepare(
            &router1, irq_handler, &probe1, svc_handler, &probe1))
        return fail("router prepare failed");
    if (nusantara_arm64_percpu_prepare(&cpu0, 0u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_prepare(&cpu1, 1u) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("CPU prepare failed");
    if (nusantara_arm64_percpu_bind(&cpu0, &router0, &irq_context0, &svc_context0,
                                    (uintptr_t)(stack0 + sizeof(stack0))) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&cpu1, &router1, &irq_context1, &svc_context1,
                                    (uintptr_t)(stack1 + sizeof(stack1))) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("CPU bind failed");
    if (nusantara_arm64_percpu_mark_ready(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&cpu1) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("CPU ready transition failed");
    if (!nusantara_arm64_exception_router_enable_percpu_dispatch())
        return fail("per-CPU trampoline install failed");

    frame.vector = 9u;
    if (nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_exception_dispatch(&frame) != &frame ||
        probe0.irq != 1u || probe1.irq != 0u || frame.x[0] != 10u)
        return fail("IRQ did not use CPU0 router");
    if (nusantara_arm64_percpu_set_current(&cpu1) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_exception_dispatch(&frame) != &frame ||
        probe1.irq != 1u || frame.x[0] != 20u)
        return fail("IRQ did not use CPU1 router");

    frame.vector = 8u;
    if (nusantara_arm64_exception_dispatch(&frame) != &frame ||
        probe1.svc != 1u || frame.x[0] != 120u || probe0.svc != 0u)
        return fail("SVC did not use CPU1 router");

    /* An invalid current CPU must never fall back to another CPU's router. */
    cpu1.magic = 0u;
    if (nusantara_arm64_exception_dispatch(&frame) != 0)
        return fail("invalid current CPU did not fail closed");

    puts("Phase 176 ARM64 per-CPU exception dispatch: PASS");
    return 0;
}
