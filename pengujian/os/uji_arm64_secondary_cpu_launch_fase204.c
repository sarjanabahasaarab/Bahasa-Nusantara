/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "secondary-cpu-launch.h"

static _Alignas(64) nusantara_arm64_secondary_boot_t boots[2];
static _Alignas(16) nusantara_arm64_percpu_t cpus[2];

typedef struct mock_context {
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
    assert(mpidr == UINT64_C(0x101) || mpidr == UINT64_C(0x102));
    nusantara_arm64_secondary_bootstrap(descriptor);
    return 0;
}

static void init_inputs(
    nusantara_arm64_fdt_boot_plan_t *plan,
    nusantara_arm64_secondary_cpu_candidate_t candidates[2],
    nusantara_arm64_secondary_cpu_resources_t resources[2],
    nusantara_arm64_secondary_cpu_launch_binding_t bindings[2])
{
    *plan = (nusantara_arm64_fdt_boot_plan_t) {
        UINT64_C(0x08000000), UINT64_C(0x10000), 2u, 1u,
        NUSANTARA_ARM64_PSCI_CONDUIT_SMC
    };
    candidates[0].target_mpidr = UINT64_C(0x101);
    candidates[1].target_mpidr = UINT64_C(0x102);
    resources[0] = (nusantara_arm64_secondary_cpu_resources_t) {
        .logical_id = 1u, .boot = &boots[0], .percpu = &cpus[0],
        .boot_stack_base = (uintptr_t)0x100000u,
        .boot_stack_size = 0x1000u,
        .exception_stack_base = (uintptr_t)0x110000u,
        .exception_stack_size = 0x1000u,
        .exception_router = (void *)(uintptr_t)1u,
        .irq_scheduler = (void *)(uintptr_t)2u,
        .syscall_service = (void *)(uintptr_t)3u
    };
    resources[1] = (nusantara_arm64_secondary_cpu_resources_t) {
        .logical_id = 2u, .boot = &boots[1], .percpu = &cpus[1],
        .boot_stack_base = (uintptr_t)0x120000u,
        .boot_stack_size = 0x1000u,
        .exception_stack_base = (uintptr_t)0x130000u,
        .exception_stack_size = 0x1000u,
        .exception_router = (void *)(uintptr_t)4u,
        .irq_scheduler = (void *)(uintptr_t)5u,
        .syscall_service = (void *)(uintptr_t)6u
    };
    bindings[0] = (nusantara_arm64_secondary_cpu_launch_binding_t) {
        (uintptr_t)&boots[0], UINT64_C(0x8000), publish_ok, 0
    };
    bindings[1] = (nusantara_arm64_secondary_cpu_launch_binding_t) {
        (uintptr_t)&boots[1], UINT64_C(0x8000), publish_ok, 0
    };
}

int main(void)
{
    nusantara_arm64_fdt_boot_plan_t plan;
    nusantara_arm64_secondary_cpu_candidate_t candidates[2];
    nusantara_arm64_secondary_cpu_resources_t resources[2];
    nusantara_arm64_secondary_cpu_launch_binding_t bindings[2];
    nusantara_arm64_secondary_cpu_start_request_t requests[2];
    nusantara_arm64_secondary_cpu_launch_result_t result;
    mock_context_t mock = { 0u };

    init_inputs(&plan, candidates, resources, bindings);

    /* Invalid physical binding must not partially prepare either CPU. */
    bindings[1].descriptor_phys = 0u;
    assert(nusantara_arm64_secondary_cpu_launch(
        &plan, candidates, resources, bindings, requests, 2u,
        mock_psci, &mock, 8u, &result) ==
        NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_BINDING);
    assert(result.prepared_count == 0u && mock.calls == 0u);
    assert(boots[0].magic == 0u && boots[1].magic == 0u);
    assert(cpus[0].magic == 0u && cpus[1].magic == 0u);

    bindings[1].descriptor_phys = (uintptr_t)&boots[1];
    assert(nusantara_arm64_secondary_cpu_launch(
        &plan, candidates, resources, bindings, requests, 2u,
        mock_psci, &mock, 8u, &result) ==
        NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_OK);
    assert(result.prepared_count == 2u);
    assert(result.accepted_count == 2u && result.online_count == 2u);
    assert(result.failed_index == SIZE_MAX);
    assert(result.batch_status == NUSANTARA_ARM64_SECONDARY_BATCH_START_OK);
    assert(mock.calls == 2u);
    assert(nusantara_arm64_secondary_get_state(&boots[0]) ==
           NUSANTARA_ARM64_SECONDARY_ONLINE);
    assert(nusantara_arm64_secondary_get_state(&boots[1]) ==
           NUSANTARA_ARM64_SECONDARY_ONLINE);

    puts("Phase 204: secondary CPU launch coordinator: PASS");
    return 0;
}
