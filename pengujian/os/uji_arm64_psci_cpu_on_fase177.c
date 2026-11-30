/* SPDX-License-Identifier: Apache-2.0 */
#include "psci.h"
#include <stdio.h>

typedef struct transport_probe {
    unsigned calls;
    nusantara_arm64_psci_conduit_t conduit;
    uint32_t function_id;
    uint64_t arg0, arg1, arg2;
    int64_t result;
} transport_probe_t;

static int64_t mock_transport(
    void *context, nusantara_arm64_psci_conduit_t conduit,
    uint32_t function_id, uint64_t arg0, uint64_t arg1, uint64_t arg2)
{
    transport_probe_t *probe = (transport_probe_t *)context;
    ++probe->calls;
    probe->conduit = conduit;
    probe->function_id = function_id;
    probe->arg0 = arg0;
    probe->arg1 = arg1;
    probe->arg2 = arg2;
    return probe->result;
}

static int fail(const char *message)
{
    fprintf(stderr, "Phase 177 ARM64 PSCI CPU_ON: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    transport_probe_t probe = {0u, 0, 0u, 0u, 0u, 0u, 0};
    int64_t result = 99;

    probe.result = 0;
    if (nusantara_arm64_psci_cpu_on_with_transport(
            mock_transport, &probe, NUSANTARA_ARM64_PSCI_CONDUIT_HVC,
            UINT64_C(0x1), (uintptr_t)0x80000u, UINT64_C(0x1234),
            &result) != NUSANTARA_ARM64_PSCI_OK)
        return fail("valid HVC request rejected");
    if (probe.calls != 1u ||
        probe.conduit != NUSANTARA_ARM64_PSCI_CONDUIT_HVC ||
        probe.function_id != NUSANTARA_ARM64_PSCI_FN_CPU_ON64 ||
        probe.arg0 != 1u || probe.arg1 != UINT64_C(0x80000) ||
        probe.arg2 != UINT64_C(0x1234) || result != 0)
        return fail("HVC function ID or argument order incorrect");

    probe.result = -4; /* PSCI_ALREADY_ON must remain distinguishable. */
    if (nusantara_arm64_psci_cpu_on_with_transport(
            mock_transport, &probe, NUSANTARA_ARM64_PSCI_CONDUIT_SMC,
            UINT64_C(0x100), (uintptr_t)0x90000u, 7u, &result) !=
            NUSANTARA_ARM64_PSCI_OK ||
        result != -4 || probe.conduit != NUSANTARA_ARM64_PSCI_CONDUIT_SMC)
        return fail("SMC result was not preserved");

    if (nusantara_arm64_psci_cpu_on_with_transport(
            mock_transport, &probe, NUSANTARA_ARM64_PSCI_CONDUIT_HVC,
            0u, (uintptr_t)0x80001u, 0u, &result) !=
            NUSANTARA_ARM64_PSCI_INVALID_ARGUMENT ||
        probe.calls != 2u)
        return fail("unaligned entry reached firmware transport");
    if (nusantara_arm64_psci_cpu_on_with_transport(
            mock_transport, &probe, (nusantara_arm64_psci_conduit_t)99,
            0u, (uintptr_t)0x80000u, 0u, &result) !=
            NUSANTARA_ARM64_PSCI_INVALID_ARGUMENT ||
        probe.calls != 2u)
        return fail("invalid conduit reached firmware transport");
    if (nusantara_arm64_psci_cpu_on_with_transport(
            mock_transport, &probe, NUSANTARA_ARM64_PSCI_CONDUIT_HVC,
            UINT64_MAX, (uintptr_t)0x80000u, 0u, &result) !=
            NUSANTARA_ARM64_PSCI_INVALID_ARGUMENT ||
        probe.calls != 2u)
        return fail("invalid MPIDR reached firmware transport");

    puts("Phase 177 ARM64 PSCI CPU_ON: PASS");
    return 0;
}
