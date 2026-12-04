/* SPDX-License-Identifier: Apache-2.0 */
#include "exception-router.h"
#include "percpu.h"
#include "user-syscall.h"
#include <stdio.h>

typedef struct probe {
    unsigned irq;
    unsigned writes;
    unsigned return_calls;
    uintptr_t marker;
    nusantara_arm64_exception_frame_t *replacement;
} probe_t;

static nusantara_arm64_exception_frame_t *irq_handler(
    void *context, nusantara_arm64_exception_frame_t *frame)
{
    probe_t *p = (probe_t *)context;
    ++p->irq;
    frame->x[0] = p->marker;
    return frame;
}

static nusantara_arm64_exception_frame_t *return_hook(
    void *context, nusantara_arm64_exception_frame_t *selected)
{
    probe_t *p = (probe_t *)context;
    ++p->return_calls;
    if (selected == 0)
        return 0;
    if (p->replacement != 0)
        return p->replacement;
    selected->x[1] = p->marker + 100u;
    return selected;
}

static int validate_user_range(void *context, uintptr_t address, size_t length)
{
    (void)context;
    return address >= 0x1000u && length <= 64u;
}

static int64_t syscall_write(void *context, uintptr_t address, size_t length)
{
    probe_t *p = (probe_t *)context;
    (void)address;
    ++p->writes;
    return (int64_t)(p->marker + length);
}

static int64_t syscall_exit(void *context, int status)
{
    (void)context;
    return status;
}

static int64_t syscall_yield(void *context)
{
    (void)context;
    return 0;
}

static int64_t syscall_getpid(void *context)
{
    probe_t *p = (probe_t *)context;
    return (int64_t)p->marker;
}

static int fail(const char *message)
{
    fprintf(stderr, "Phase 189 ARM64 exception-return hook: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    static nusantara_arm64_percpu_t cpu0;
    static nusantara_arm64_percpu_t cpu1;
    static nusantara_arm64_exception_router_t router0;
    static nusantara_arm64_exception_router_t router1;
    static nusantara_arm64_user_syscall_service_t service0;
    static nusantara_arm64_user_syscall_service_t service1;
    static probe_t probe0 = {0u, 0u, 0u, 10u, 0};
    static probe_t probe1 = {0u, 0u, 0u, 20u, 0};
    static const nusantara_arm64_user_syscall_ops_t ops0 = {
        &probe0, validate_user_range, syscall_write, syscall_exit, syscall_yield, 0, 0,
        syscall_getpid
    };
    static const nusantara_arm64_user_syscall_ops_t ops1 = {
        &probe1, validate_user_range, syscall_write, syscall_exit, syscall_yield, 0, 0,
        syscall_getpid
    };
    _Alignas(16) static unsigned char stack0[256];
    _Alignas(16) static unsigned char stack1[256];
    _Alignas(16) static nusantara_arm64_exception_frame_t frame;
    _Alignas(16) static nusantara_arm64_exception_frame_t alternate_frame;

    if (!nusantara_arm64_user_syscall_service_prepare(&service0, &ops0) ||
        !nusantara_arm64_user_syscall_service_prepare(&service1, &ops1))
        return fail("independent syscall service preparation failed");

    if (!nusantara_arm64_exception_router_prepare(
            &router0, irq_handler, &probe0,
            nusantara_arm64_user_syscall_service_handle, &service0) ||
        !nusantara_arm64_exception_router_prepare(
            &router1, irq_handler, &probe1,
            nusantara_arm64_user_syscall_service_handle, &service1))
        return fail("router prepare failed");
    /* Reconfiguration after publication must fail without replacing contexts. */
    if (nusantara_arm64_exception_router_prepare(
            &router0, irq_handler, &probe1,
            nusantara_arm64_user_syscall_service_handle, &service1) ||
        router0.irq_context != &probe0 ||
        router0.syscall_context != &service0)
        return fail("router prepare allowed replacement after publication");

    if (!nusantara_arm64_exception_router_bind_return_hook(
            &router0, return_hook, &probe0))
        return fail("CPU0 exception-return hook binding failed");
    if (nusantara_arm64_exception_router_bind_return_hook(
            &router0, return_hook, &probe1) ||
        router0.exception_return_context != &probe0)
        return fail("exception-return hook allowed replacement");

    if (nusantara_arm64_percpu_prepare(&cpu0, 0u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_prepare(&cpu1, 1u) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("CPU prepare failed");

    if (nusantara_arm64_percpu_bind(&cpu0, &router0, &probe0, &service0,
                                    (uintptr_t)(stack0 + sizeof(stack0))) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&cpu1, &router1, &probe1, &service1,
                                    (uintptr_t)(stack1 + sizeof(stack1))) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("CPU bind failed");

    if (nusantara_arm64_percpu_mark_ready(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&cpu1) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("CPU ready transition failed");

    if (!nusantara_arm64_exception_router_enable_percpu_dispatch())
        return fail("per-CPU trampoline install failed");

    frame.vector = 9u;
    probe0.replacement = &alternate_frame;
    if (nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_exception_dispatch(&frame) != &alternate_frame ||
        probe0.irq != 1u || probe1.irq != 0u || frame.x[0] != 10u ||
        probe0.return_calls != 1u)
        return fail("CPU0 return hook did not select its alternate saved frame");
    probe0.replacement = 0;

    if (nusantara_arm64_percpu_set_current(&cpu1) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_exception_dispatch(&frame) != &frame ||
        probe1.irq != 1u || frame.x[0] != 20u || probe1.return_calls != 0u)
        return fail("IRQ did not use CPU1 scheduler context");

    frame.vector = 8u;
    frame.esr_el1 = (UINT64_C(0x15) << 26) | NUSANTARA_ARM64_SVC_IMMEDIATE;
    frame.x[8] = NUSANTARA_ARM64_SYSCALL_WRITE;
    frame.x[0] = 0x1000u;
    frame.x[1] = 3u;
    if (nusantara_arm64_exception_dispatch(&frame) != &frame ||
        probe1.writes != 1u || probe0.writes != 0u || frame.x[0] != 23u ||
        probe0.return_calls != 1u)
        return fail("CPU1 SVC used another CPU's syscall service");

    frame.x[8] = NUSANTARA_ARM64_SYSCALL_GETPID;
    frame.x[0] = UINT64_C(0xaaaaaaaa);
    if (nusantara_arm64_exception_dispatch(&frame) != &frame ||
        frame.x[0] != 20u || probe0.writes != 0u)
        return fail("CPU1 GETPID did not use its own syscall service");

    if (nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("CPU0 current selection failed");
    frame.x[8] = NUSANTARA_ARM64_SYSCALL_WRITE;
    frame.x[0] = 0x1000u;
    frame.x[1] = 5u;
    if (nusantara_arm64_exception_dispatch(&frame) != &frame ||
        probe0.writes != 1u || probe1.writes != 1u || frame.x[0] != 15u ||
        frame.x[1] != 110u || probe0.return_calls != 2u)
        return fail("CPU0 SVC did not use its own syscall service");

    frame.x[8] = NUSANTARA_ARM64_SYSCALL_GETPID;
    frame.x[0] = UINT64_C(0xbbbbbbbb);
    if (nusantara_arm64_exception_dispatch(&frame) != &frame ||
        frame.x[0] != 10u || probe1.writes != 1u)
        return fail("CPU0 GETPID did not use its own syscall service");

    /* A mismatched router context must fail closed, never dispatch cross-CPU. */
    router0.syscall_context = &service1;
    if (nusantara_arm64_exception_dispatch(&frame) != 0)
        return fail("mismatched per-CPU syscall service was accepted");

    /* Invalid current CPU state must never fall back to another CPU's router. */
    router0.syscall_context = &service0;
    cpu0.magic = 0u;
    if (nusantara_arm64_exception_dispatch(&frame) != 0)
        return fail("invalid current CPU did not fail closed");

    puts("Phase 189 ARM64 exception-return frame selection: PASS");
    return 0;
}
