/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-boot.h"
#include <stdio.h>

typedef struct start_probe {
    unsigned publish_calls;
    unsigned transport_calls;
    uint64_t target;
    uint64_t entry;
    uint64_t context_id;
    uint32_t function_id;
    nusantara_arm64_psci_conduit_t conduit;
    int64_t firmware_result;
    int publish_ok;
} start_probe_t;

static int publish_descriptor(void *context,
    const nusantara_arm64_secondary_boot_t *boot)
{
    start_probe_t *p = context;
    ++p->publish_calls;
    return p->publish_ok && boot->state == NUSANTARA_ARM64_SECONDARY_PREPARED;
}

static int64_t mock_psci(void *context, nusantara_arm64_psci_conduit_t conduit,
    uint32_t function_id, uint64_t arg0, uint64_t arg1, uint64_t arg2)
{
    start_probe_t *p = context;
    ++p->transport_calls;
    p->conduit = conduit;
    p->function_id = function_id;
    p->target = arg0;
    p->entry = arg1;
    p->context_id = arg2;
    return p->firmware_result;
}

static int fail(const char *message)
{
    fprintf(stderr, "Phase 181 PSCI secondary start: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    static nusantara_arm64_percpu_t cpu;
    static nusantara_arm64_secondary_boot_t boot;
    static int router, scheduler, syscall_service;
    _Alignas(16) static unsigned char exception_stack[1024];
    _Alignas(16) static unsigned char secondary_stack[2048];
    start_probe_t probe = {0};
    int64_t result = 77;

    if (nusantara_arm64_percpu_prepare(&cpu, 1u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&cpu, &router, &scheduler, &syscall_service,
            (uintptr_t)(exception_stack + sizeof(exception_stack))) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&cpu) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_secondary_prepare(&boot, 1u, UINT64_C(0x10203),
            (uintptr_t)(secondary_stack + sizeof(secondary_stack)), &cpu) !=
            NUSANTARA_ARM64_SECONDARY_PREPARED)
        return fail("unable to prepare CPU/per-CPU handoff");

    probe.publish_ok = 1;
    probe.firmware_result = 0;
    if (nusantara_arm64_secondary_start_with_transport(&boot,
            (uintptr_t)0x80000u, (uintptr_t)0x90000u,
            NUSANTARA_ARM64_PSCI_CONDUIT_HVC, mock_psci, &probe,
            publish_descriptor, &probe, &result) !=
            NUSANTARA_ARM64_SECONDARY_START_OK)
        return fail("valid secondary start request rejected");
    if (probe.publish_calls != 1u || probe.transport_calls != 1u ||
        probe.function_id != NUSANTARA_ARM64_PSCI_FN_CPU_ON64 ||
        probe.conduit != NUSANTARA_ARM64_PSCI_CONDUIT_HVC ||
        probe.target != UINT64_C(0x10203) ||
        probe.entry != UINT64_C(0x90000) ||
        probe.context_id != UINT64_C(0x80000) || result != 0)
        return fail("publish/PSCI argument ordering is incorrect");
    if (nusantara_arm64_secondary_get_state(&boot) !=
        NUSANTARA_ARM64_SECONDARY_PREPARED)
        return fail("CPU_ON request incorrectly claimed CPU ONLINE");

    probe.publish_calls = 0u;
    probe.transport_calls = 0u;
    probe.publish_ok = 0;
    if (nusantara_arm64_secondary_start_with_transport(&boot,
            (uintptr_t)0x80000u, (uintptr_t)0x90000u,
            NUSANTARA_ARM64_PSCI_CONDUIT_HVC, mock_psci, &probe,
            publish_descriptor, &probe, &result) !=
            NUSANTARA_ARM64_SECONDARY_START_PUBLISH_FAILED ||
        probe.transport_calls != 0u)
        return fail("PSCI invoked before descriptor publication");

    probe.publish_ok = 1;
    probe.firmware_result = -4; /* Preserve PSCI_ALREADY_ON for caller policy. */
    if (nusantara_arm64_secondary_start_with_transport(&boot,
            (uintptr_t)0x80000u, (uintptr_t)0x90000u,
            NUSANTARA_ARM64_PSCI_CONDUIT_SMC, mock_psci, &probe,
            publish_descriptor, &probe, &result) !=
            NUSANTARA_ARM64_SECONDARY_START_OK || result != -4)
        return fail("raw firmware status was not preserved");

    if (nusantara_arm64_secondary_start_with_transport(&boot,
            (uintptr_t)0x80001u, (uintptr_t)0x90000u,
            NUSANTARA_ARM64_PSCI_CONDUIT_HVC, mock_psci, &probe,
            publish_descriptor, &probe, &result) !=
            NUSANTARA_ARM64_SECONDARY_START_INVALID_ARGUMENT)
        return fail("unaligned physical descriptor was accepted");

    boot.state = NUSANTARA_ARM64_SECONDARY_ONLINE;
    if (nusantara_arm64_secondary_start_with_transport(&boot,
            (uintptr_t)0x80000u, (uintptr_t)0x90000u,
            NUSANTARA_ARM64_PSCI_CONDUIT_HVC, mock_psci, &probe,
            publish_descriptor, &probe, &result) !=
            NUSANTARA_ARM64_SECONDARY_START_NOT_PREPARED)
        return fail("already-started descriptor was accepted");

    puts("Phase 181 PSCI secondary start: PASS");
    return 0;
}
