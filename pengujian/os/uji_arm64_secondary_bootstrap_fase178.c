/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-boot.h"
#include <stdio.h>

static int fail(const char *message)
{
    fprintf(stderr, "Phase 178 ARM64 secondary bootstrap: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    static nusantara_arm64_percpu_t cpu, pending_cpu;
    static nusantara_arm64_secondary_boot_t boot, pending_boot;
    static int router, scheduler, syscall_service;
    static int pending_router, pending_scheduler, pending_syscall_service;
    _Alignas(16) static unsigned char exception_stack[1024];
    _Alignas(16) static unsigned char secondary_stack[2048];

    if (nusantara_arm64_percpu_prepare(&cpu, 1u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&cpu, &router, &scheduler, &syscall_service,
            (uintptr_t)(exception_stack + sizeof(exception_stack))) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&cpu) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("per-CPU prerequisites failed");

    if (nusantara_arm64_secondary_prepare(&boot, 1u, UINT64_C(0x100),
            (uintptr_t)(secondary_stack + sizeof(secondary_stack)), &cpu) !=
            NUSANTARA_ARM64_SECONDARY_PREPARED)
        return fail("valid handoff descriptor rejected");
    if (nusantara_arm64_secondary_get_state(&boot) !=
            NUSANTARA_ARM64_SECONDARY_PREPARED)
        return fail("PREPARED state not published");

    /* Host simulation calls the C half; QEMU will exercise the assembly half. */
    nusantara_arm64_secondary_bootstrap((uint64_t)(uintptr_t)&boot);
    if (nusantara_arm64_secondary_get_state(&boot) !=
            NUSANTARA_ARM64_SECONDARY_ONLINE ||
        nusantara_arm64_percpu_current() != &cpu)
        return fail("secondary did not publish ONLINE with its per-CPU pointer");

    nusantara_arm64_secondary_bootstrap((uint64_t)(uintptr_t)&boot);
    if (nusantara_arm64_secondary_get_state(&boot) !=
            NUSANTARA_ARM64_SECONDARY_ONLINE)
        return fail("duplicate bootstrap changed terminal state");
    if (nusantara_arm64_secondary_wait_online(&boot, 1u) !=
            NUSANTARA_ARM64_SECONDARY_WAIT_ONLINE)
        return fail("bounded waiter did not observe ONLINE");
    if (nusantara_arm64_secondary_wait_online(&boot, 0u) !=
            NUSANTARA_ARM64_SECONDARY_WAIT_INVALID_ARGUMENT)
        return fail("zero poll limit was accepted");

    if (nusantara_arm64_percpu_prepare(&pending_cpu, 2u) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&pending_cpu, &pending_router,
            &pending_scheduler, &pending_syscall_service,
            (uintptr_t)(exception_stack + sizeof(exception_stack))) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&pending_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_secondary_prepare(&pending_boot, 2u,
            UINT64_C(0x200),
            (uintptr_t)(secondary_stack + sizeof(secondary_stack)),
            &pending_cpu) != NUSANTARA_ARM64_SECONDARY_PREPARED)
        return fail("second pending CPU descriptor setup failed");
    if (nusantara_arm64_secondary_wait_online(&pending_boot, 3u) !=
            NUSANTARA_ARM64_SECONDARY_WAIT_TIMEOUT)
        return fail("bounded waiter did not time out for PREPARED CPU");

    /* A valid header with a damaged per-CPU payload must fail explicitly. */
    pending_cpu.flags &= ~NUSANTARA_ARM64_PERCPU_READY;
    nusantara_arm64_secondary_bootstrap((uint64_t)(uintptr_t)&pending_boot);
    if (nusantara_arm64_secondary_get_state(&pending_boot) !=
            NUSANTARA_ARM64_SECONDARY_FAILED)
        return fail("invalid per-CPU payload remained PREPARED");
    if (nusantara_arm64_secondary_wait_online(&pending_boot, 1u) !=
            NUSANTARA_ARM64_SECONDARY_WAIT_FAILED)
        return fail("waiter did not distinguish bootstrap failure from timeout");

    boot.magic = 0u;
    if (nusantara_arm64_secondary_wait_online(&boot, 1u) !=
            NUSANTARA_ARM64_SECONDARY_WAIT_FAILED)
        return fail("corrupt descriptor was not reported as FAILED");
    if (nusantara_arm64_secondary_get_state(&boot) !=
            NUSANTARA_ARM64_SECONDARY_FAILED)
        return fail("corrupt descriptor was accepted");

    puts("Phase 178 ARM64 secondary bootstrap: PASS");
    return 0;
}
