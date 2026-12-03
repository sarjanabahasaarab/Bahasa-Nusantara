/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-launch.h"

static int valid_conduit(nusantara_arm64_psci_conduit_t conduit)
{
    return conduit == NUSANTARA_ARM64_PSCI_CONDUIT_HVC ||
           conduit == NUSANTARA_ARM64_PSCI_CONDUIT_SMC;
}

nusantara_arm64_secondary_cpu_launch_status_t
nusantara_arm64_secondary_cpu_launch(
    const nusantara_arm64_fdt_boot_plan_t *plan,
    const nusantara_arm64_secondary_cpu_candidate_t *candidates,
    const nusantara_arm64_secondary_cpu_resources_t *resources,
    const nusantara_arm64_secondary_cpu_launch_binding_t *bindings,
    nusantara_arm64_secondary_cpu_start_request_t *request_scratch,
    size_t request_capacity,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    uint32_t poll_limit,
    nusantara_arm64_secondary_cpu_launch_result_t *result)
{
    size_t prepared = 0u;
    size_t accepted = 0u;
    size_t online = 0u;
    size_t failed = SIZE_MAX;
    nusantara_arm64_secondary_batch_start_status_t batch_status =
        NUSANTARA_ARM64_SECONDARY_BATCH_START_INVALID_ARGUMENT;
    nusantara_arm64_secondary_resources_status_t resource_status;

    if (result != 0) {
        result->prepared_count = 0u;
        result->accepted_count = 0u;
        result->online_count = 0u;
        result->failed_index = SIZE_MAX;
        result->batch_status =
            NUSANTARA_ARM64_SECONDARY_BATCH_START_INVALID_ARGUMENT;
    }
    if (plan == 0 || result == 0)
        return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_ARGUMENT;
    if (!valid_conduit(plan->psci_conduit))
        return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_PLAN;

    if (plan->secondary_cpu_count == 0u)
        return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_OK;

    if (candidates == 0 || resources == 0 || bindings == 0 ||
        request_scratch == 0 || transport == 0 || poll_limit == 0u)
        return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_ARGUMENT;
    if (request_capacity < plan->secondary_cpu_count)
        return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_CAPACITY;

    /*
     * Validate every platform binding before preparing even the first
     * per-CPU slot. Entry addresses may intentionally be shared; descriptor
     * physical addresses must be unique and satisfy the trampoline ABI.
     */
    for (size_t i = 0u; i < plan->secondary_cpu_count; ++i) {
        const nusantara_arm64_secondary_cpu_launch_binding_t *b =
            &bindings[i];
        if (b->descriptor_phys == 0u || b->entry_phys == 0u ||
            (b->descriptor_phys & 63u) != 0u ||
            (b->entry_phys & 3u) != 0u || b->publish == 0 ||
            candidates[i].target_mpidr == UINT64_MAX)
            return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_BINDING;
        for (size_t j = 0u; j < i; ++j) {
            if (b->descriptor_phys == bindings[j].descriptor_phys ||
                candidates[i].target_mpidr ==
                    candidates[j].target_mpidr)
                return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_BINDING;
        }
    }

    resource_status = nusantara_arm64_secondary_cpu_resources_prepare(
        candidates, resources, plan->secondary_cpu_count, &prepared);
    result->prepared_count = prepared;
    if (resource_status != NUSANTARA_ARM64_SECONDARY_RESOURCES_OK)
        return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_RESOURCE_FAILED;

    for (size_t i = 0u; i < plan->secondary_cpu_count; ++i) {
        request_scratch[i].boot = resources[i].boot;
        request_scratch[i].descriptor_phys = bindings[i].descriptor_phys;
        request_scratch[i].entry_phys = bindings[i].entry_phys;
        request_scratch[i].publish = bindings[i].publish;
        request_scratch[i].publish_context = bindings[i].publish_context;
    }

    batch_status = nusantara_arm64_secondary_cpu_batch_start(
        request_scratch, plan->secondary_cpu_count, plan->psci_conduit,
        transport, transport_context, poll_limit, &accepted, &online,
        &failed);
    result->accepted_count = accepted;
    result->online_count = online;
    result->failed_index = failed;
    result->batch_status = batch_status;
    if (batch_status != NUSANTARA_ARM64_SECONDARY_BATCH_START_OK)
        return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_BATCH_FAILED;
    return NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_OK;
}
