/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "secondary-cpu-resources.h"

static _Alignas(64) nusantara_arm64_secondary_boot_t boots[2];
static _Alignas(16) nusantara_arm64_percpu_t percpu[2];

static void init_resources(nusantara_arm64_secondary_cpu_resources_t r[2])
{
    r[0] = (nusantara_arm64_secondary_cpu_resources_t) {
        .logical_id = 1u, .boot = &boots[0], .percpu = &percpu[0],
        .boot_stack_base = UINTPTR_C(0x100000),
        .boot_stack_size = 0x1000u,
        .exception_stack_base = UINTPTR_C(0x110000),
        .exception_stack_size = 0x1000u,
        .exception_router = (void *)(uintptr_t)1u,
        .irq_scheduler = (void *)(uintptr_t)2u,
        .syscall_service = (void *)(uintptr_t)3u
    };
    r[1] = (nusantara_arm64_secondary_cpu_resources_t) {
        .logical_id = 2u, .boot = &boots[1], .percpu = &percpu[1],
        .boot_stack_base = UINTPTR_C(0x120000),
        .boot_stack_size = 0x1000u,
        .exception_stack_base = UINTPTR_C(0x130000),
        .exception_stack_size = 0x1000u,
        .exception_router = (void *)(uintptr_t)4u,
        .irq_scheduler = (void *)(uintptr_t)5u,
        .syscall_service = (void *)(uintptr_t)6u
    };
}

int main(void)
{
    const nusantara_arm64_secondary_cpu_candidate_t candidates[2] = {
        { UINT64_C(1) }, { UINT64_C(2) }
    };
    nusantara_arm64_secondary_cpu_resources_t resources[2];
    size_t prepared = 99u;

    init_resources(resources);
    assert(nusantara_arm64_secondary_cpu_resources_prepare(
        candidates, resources, 2u, &prepared) ==
        NUSANTARA_ARM64_SECONDARY_RESOURCES_OK);
    assert(prepared == 2u);
    assert(nusantara_arm64_secondary_get_state(&boots[0]) ==
           NUSANTARA_ARM64_SECONDARY_PREPARED);
    assert(nusantara_arm64_secondary_get_state(&boots[1]) ==
           NUSANTARA_ARM64_SECONDARY_PREPARED);
    assert(nusantara_arm64_percpu_validate(&percpu[0]));
    assert(nusantara_arm64_percpu_validate(&percpu[1]));
    assert(boots[0].target_mpidr == UINT64_C(1));
    assert(boots[1].target_mpidr == UINT64_C(2));

    /* Duplicate MPIDR must fail in preflight without touching either slot. */
    {
        _Alignas(64) nusantara_arm64_secondary_boot_t fresh_boots[2] = {{0}};
        _Alignas(16) nusantara_arm64_percpu_t fresh_percpu[2] = {{0}};
        const nusantara_arm64_secondary_cpu_candidate_t duplicate[2] = {
            { UINT64_C(7) }, { UINT64_C(7) }
        };
        init_resources(resources);
        resources[0].boot = &fresh_boots[0];
        resources[1].boot = &fresh_boots[1];
        resources[0].percpu = &fresh_percpu[0];
        resources[1].percpu = &fresh_percpu[1];
        prepared = 99u;
        assert(nusantara_arm64_secondary_cpu_resources_prepare(
            duplicate, resources, 2u, &prepared) ==
            NUSANTARA_ARM64_SECONDARY_RESOURCES_OVERLAPPING_STORAGE);
        assert(prepared == 0u);
        assert(fresh_boots[0].magic == 0u && fresh_boots[1].magic == 0u);
        assert(fresh_percpu[0].magic == 0u && fresh_percpu[1].magic == 0u);
    }

    /* Overlapping stack ranges are rejected before any descriptor is written. */
    {
        _Alignas(64) nusantara_arm64_secondary_boot_t fresh_boots[2] = {{0}};
        _Alignas(16) nusantara_arm64_percpu_t fresh_percpu[2] = {{0}};
        init_resources(resources);
        resources[0].boot = &fresh_boots[0];
        resources[1].boot = &fresh_boots[1];
        resources[0].percpu = &fresh_percpu[0];
        resources[1].percpu = &fresh_percpu[1];
        resources[1].boot_stack_base = resources[0].boot_stack_base + 0x800u;
        prepared = 99u;
        assert(nusantara_arm64_secondary_cpu_resources_prepare(
            candidates, resources, 2u, &prepared) ==
            NUSANTARA_ARM64_SECONDARY_RESOURCES_OVERLAPPING_STORAGE);
        assert(prepared == 0u);
        assert(fresh_boots[0].magic == 0u && fresh_boots[1].magic == 0u);
    }

    puts("Phase 202: secondary CPU resource preparation: PASS");
    return 0;
}
