/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-boot.h"

nusantara_arm64_secondary_cpu_boot_status_t
nusantara_arm64_secondary_cpu_boot_from_fdt(
    const void *fdt, size_t fdt_bytes, uint64_t boot_mpidr,
    const nusantara_arm64_secondary_cpu_boot_storage_t *storage,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    uint32_t poll_limit,
    nusantara_arm64_secondary_cpu_boot_result_t *result)
{
    nusantara_arm64_fdt_boot_plan_t plan;
    nusantara_arm64_secondary_cpu_launch_result_t launch;
    nusantara_arm64_fdt_boot_plan_status_t discovery;
    nusantara_arm64_secondary_cpu_launch_status_t launch_status;

    if (result != 0) {
        result->plan.distributor_base = 0u;
        result->plan.distributor_length = 0u;
        result->plan.secondary_cpu_count = 0u;
        result->plan.redistributor_region_count = 0u;
        result->plan.psci_conduit = (nusantara_arm64_psci_conduit_t)0;
        result->discovery_status = NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_ARGUMENT;
        result->launch_status = NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_ARGUMENT;
        result->launch.prepared_count = 0u;
        result->launch.accepted_count = 0u;
        result->launch.online_count = 0u;
        result->launch.failed_index = SIZE_MAX;
        result->launch.batch_status =
            NUSANTARA_ARM64_SECONDARY_BATCH_START_INVALID_ARGUMENT;
    }
    if (fdt == 0 || fdt_bytes == 0u || storage == 0 || result == 0 ||
        storage->cpu_scratch == 0 || storage->cpu_capacity == 0u ||
        storage->candidate_scratch == 0 || storage->candidate_capacity == 0u ||
        storage->redistributor_scratch == 0 ||
        storage->redistributor_scratch_capacity == 0u ||
        (storage->secondary_cpu_capacity != 0u &&
         storage->secondary_cpus == 0) ||
        (storage->redistributor_capacity != 0u &&
         storage->redistributor_regions == 0))
        return NUSANTARA_ARM64_SECONDARY_CPU_BOOT_INVALID_ARGUMENT;

    discovery = nusantara_arm64_fdt_build_secondary_boot_plan(
        fdt, fdt_bytes, boot_mpidr,
        storage->cpu_scratch, storage->cpu_capacity,
        storage->candidate_scratch, storage->candidate_capacity,
        storage->redistributor_scratch,
        storage->redistributor_scratch_capacity,
        storage->secondary_cpus, storage->secondary_cpu_capacity,
        storage->redistributor_regions, storage->redistributor_capacity,
        &plan);
    result->discovery_status = discovery;
    if (discovery != NUSANTARA_ARM64_FDT_BOOT_PLAN_OK)
        return NUSANTARA_ARM64_SECONDARY_CPU_BOOT_DISCOVERY_FAILED;

    if (plan.secondary_cpu_count != 0u &&
        (transport == 0 || poll_limit == 0u ||
         storage->resources == 0 || storage->bindings == 0 ||
         storage->request_scratch == 0)) {
        result->plan = plan;
        result->launch_status =
            NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_ARGUMENT;
        return NUSANTARA_ARM64_SECONDARY_CPU_BOOT_LAUNCH_FAILED;
    }

    launch_status = nusantara_arm64_secondary_cpu_launch(
        &plan, storage->secondary_cpus, storage->resources,
        storage->bindings, storage->request_scratch,
        storage->request_capacity, transport, transport_context,
        poll_limit, &launch);
    result->plan = plan;
    result->launch = launch;
    result->launch_status = launch_status;
    if (launch_status != NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_OK)
        return NUSANTARA_ARM64_SECONDARY_CPU_BOOT_LAUNCH_FAILED;
    return NUSANTARA_ARM64_SECONDARY_CPU_BOOT_OK;
}
