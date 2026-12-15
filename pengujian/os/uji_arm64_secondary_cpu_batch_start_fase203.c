/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "secondary-cpu-batch-start.h"

static _Alignas(64) nusantara_arm64_secondary_boot_t boots[3];
static _Alignas(16) nusantara_arm64_percpu_t cpus[3];

typedef struct mock_context {
    uint64_t reject_mpidr;
    size_t calls;
} mock_context_t;

static int publish_ok(void *context,
                      const nusantara_arm64_secondary_boot_t *boot)
{
    (void)context;
    return boot != 0;
}

static int64_t mock_psci(void *context, nusantara_arm64_psci_conduit_t conduit,
                         uint32_t function_id, uint64_t mpidr,
                         uint64_t entry, uint64_t descriptor)
{
    mock_context_t *mock = (mock_context_t *)context;
    ++mock->calls;
    assert(conduit == NUSANTARA_ARM64_PSCI_CONDUIT_SMC);
    assert(function_id == NUSANTARA_ARM64_PSCI_FN_CPU_ON64);
    assert(entry == UINT64_C(0x8000));
    if (mpidr == mock->reject_mpidr)
        return INT64_C(-4);
    nusantara_arm64_secondary_bootstrap(descriptor);
    return 0;
}

static void prepare_cpu(size_t i, uint32_t logical_id, uint64_t mpidr)
{
    assert(nusantara_arm64_percpu_prepare(&cpus[i], logical_id) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(
        &cpus[i], (void *)(uintptr_t)1u, (void *)(uintptr_t)2u,
        (void *)(uintptr_t)3u, (uintptr_t)(0x9000u + i * 0x1000u)) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(&cpus[i]) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_secondary_prepare(
        &boots[i], logical_id, mpidr, (uintptr_t)(0xa000u + i * 0x1000u),
        &cpus[i]) == NUSANTARA_ARM64_SECONDARY_PREPARED);
}

int main(void)
{
    nusantara_arm64_secondary_cpu_start_request_t requests[2];
    mock_context_t mock = { UINT64_MAX, 0u };
    size_t accepted = 99u, online = 99u, failed = 99u;

    prepare_cpu(0u, 1u, UINT64_C(0x101));
    prepare_cpu(1u, 2u, UINT64_C(0x102));
    requests[0] = (nusantara_arm64_secondary_cpu_start_request_t) {
        &boots[0], (uintptr_t)&boots[0], UINT64_C(0x8000), publish_ok, 0
    };
    requests[1] = (nusantara_arm64_secondary_cpu_start_request_t) {
        &boots[1], (uintptr_t)&boots[1], UINT64_C(0x8000), publish_ok, 0
    };

    assert(nusantara_arm64_secondary_cpu_batch_start(
        requests, 2u, NUSANTARA_ARM64_PSCI_CONDUIT_SMC, mock_psci, &mock,
        8u, &accepted, &online, &failed) ==
        NUSANTARA_ARM64_SECONDARY_BATCH_START_OK);
    assert(accepted == 2u && online == 2u && failed == SIZE_MAX);
    assert(mock.calls == 2u);
    assert(nusantara_arm64_secondary_get_state(&boots[0]) ==
           NUSANTARA_ARM64_SECONDARY_ONLINE);
    assert(nusantara_arm64_secondary_get_state(&boots[1]) ==
           NUSANTARA_ARM64_SECONDARY_ONLINE);

    /* Whole-batch preflight prevents starting CPU 0 when CPU 1 is duplicated. */
    {
        mock_context_t untouched = { UINT64_MAX, 0u };
        prepare_cpu(2u, 3u, UINT64_C(0x103));
        requests[0].boot = &boots[2];
        requests[0].descriptor_phys = (uintptr_t)&boots[2];
        requests[1].boot = &boots[2];
        requests[1].descriptor_phys = (uintptr_t)&boots[2];
        accepted = online = 99u;
        failed = 99u;
        assert(nusantara_arm64_secondary_cpu_batch_start(
            requests, 2u, NUSANTARA_ARM64_PSCI_CONDUIT_SMC, mock_psci,
            &untouched, 8u, &accepted, &online, &failed) ==
            NUSANTARA_ARM64_SECONDARY_BATCH_START_DUPLICATE_RESOURCE);
        assert(accepted == 0u && online == 0u && failed == SIZE_MAX);
        assert(untouched.calls == 0u);
        assert(nusantara_arm64_secondary_get_state(&boots[2]) ==
               NUSANTARA_ARM64_SECONDARY_PREPARED);
    }

    /* Firmware rejection preserves the accepted/online prefix. */
    {
        mock_context_t reject_second = { UINT64_C(0x105), 0u };
        prepare_cpu(0u, 4u, UINT64_C(0x104));
        prepare_cpu(1u, 5u, UINT64_C(0x105));
        requests[0].boot = &boots[0];
        requests[0].descriptor_phys = (uintptr_t)&boots[0];
        requests[1].boot = &boots[1];
        requests[1].descriptor_phys = (uintptr_t)&boots[1];
        accepted = online = 99u;
        failed = SIZE_MAX;
        assert(nusantara_arm64_secondary_cpu_batch_start(
            requests, 2u, NUSANTARA_ARM64_PSCI_CONDUIT_SMC, mock_psci,
            &reject_second, 8u, &accepted, &online, &failed) ==
            NUSANTARA_ARM64_SECONDARY_BATCH_START_CPU_FAILED);
        assert(accepted == 1u && online == 1u && failed == 1u);
        assert(mock.calls == 2u);
        assert(nusantara_arm64_secondary_get_state(&boots[0]) ==
               NUSANTARA_ARM64_SECONDARY_ONLINE);
        assert(nusantara_arm64_secondary_get_state(&boots[1]) ==
               NUSANTARA_ARM64_SECONDARY_PREPARED);
    }

    puts("Phase 203: secondary CPU batch start: PASS");
    return 0;
}
