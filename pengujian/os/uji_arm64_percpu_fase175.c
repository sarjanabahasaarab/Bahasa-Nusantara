/* SPDX-License-Identifier: Apache-2.0 */
#include "percpu.h"
#include <stdio.h>
#include <string.h>

static int fail(const char *message) {
    fprintf(stderr, "Phase 175 ARM64 per-CPU: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    static nusantara_arm64_percpu_t cpu0;
    static nusantara_arm64_percpu_t cpu1;
    _Alignas(16) static unsigned char misaligned_storage[sizeof(nusantara_arm64_percpu_t) + 16u];
    nusantara_arm64_percpu_t *misaligned =
        (nusantara_arm64_percpu_t *)(void *)(misaligned_storage + 1u);
    int router0, irq0, svc0, router1, irq1, svc1;
    const uintptr_t stack0 = (uintptr_t)0x10000u;
    const uintptr_t stack1 = (uintptr_t)0x20000u;

    if (nusantara_arm64_percpu_prepare(misaligned, 7u) !=
        NUSANTARA_ARM64_PERCPU_INVALID_ARGUMENT)
        return fail("misaligned structure accepted");
    if (nusantara_arm64_percpu_prepare(&cpu0, 0u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_prepare(&cpu1, 1u) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("prepare failed");
    if (nusantara_arm64_percpu_mark_ready(&cpu0) !=
        NUSANTARA_ARM64_PERCPU_NOT_READY)
        return fail("unbound CPU marked ready");
    if (nusantara_arm64_percpu_set_current(&cpu0) !=
        NUSANTARA_ARM64_PERCPU_NOT_READY)
        return fail("unready CPU installed as current");
    if (nusantara_arm64_percpu_bind(&cpu0, &router0, &irq0, &svc0,
                                    stack0 + 1u) !=
        NUSANTARA_ARM64_PERCPU_INVALID_ARGUMENT)
        return fail("unaligned exception stack accepted");
    if (nusantara_arm64_percpu_bind(&cpu0, &router0, &irq0, &svc0, stack0) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&cpu1, &router1, &irq1, &svc1, stack1) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("bind failed");
    if (nusantara_arm64_percpu_mark_ready(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&cpu1) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("ready transition failed");
    if (nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_current() != &cpu0)
        return fail("CPU0 current accessor mismatch");
    if (nusantara_arm64_percpu_set_current(&cpu1) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_current() != &cpu1)
        return fail("CPU1 current accessor mismatch");
    if (cpu0.logical_id != 0u || cpu1.logical_id != 1u ||
        cpu0.exception_router != &router0 || cpu1.syscall_service != &svc1)
        return fail("per-CPU ownership mismatch");
    if (nusantara_arm64_percpu_bind(&cpu0, &router0, &irq0, &svc0, stack0) !=
        NUSANTARA_ARM64_PERCPU_INVALID_STATE)
        return fail("ready CPU rebound unexpectedly");
    cpu1.magic = 0u;
    if (nusantara_arm64_percpu_validate(&cpu1))
        return fail("corrupt magic accepted");
    puts("Phase 175 ARM64 per-CPU state API: PASS");
    return 0;
}
