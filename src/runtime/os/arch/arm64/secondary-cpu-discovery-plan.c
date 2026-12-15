/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-discovery-plan.h"
#include "fdt-psci.h"

nusantara_arm64_secondary_discovery_status_t
nusantara_arm64_secondary_cpu_plan_from_fdt(
    const void *fdt, size_t fdt_bytes, uint64_t boot_mpidr,
    nusantara_arm64_fdt_cpu_t *cpu_scratch, size_t cpu_capacity,
    nusantara_arm64_secondary_cpu_candidate_t *output,
    size_t output_capacity, size_t *output_count,
    nusantara_arm64_psci_conduit_t *conduit_out)
{
    nusantara_arm64_psci_conduit_t conduit;
    nusantara_arm64_fdt_psci_status_t psci_status;
    nusantara_arm64_secondary_cpu_plan_status_t plan_status;
    size_t cpu_count = 0u;

    if (output_count != 0)
        *output_count = 0u;
    if (fdt == 0 || fdt_bytes == 0u || cpu_scratch == 0 ||
        cpu_capacity == 0u || output_count == 0 || conduit_out == 0 ||
        (output_capacity != 0u && output == 0))
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_ARGUMENT;

    psci_status = nusantara_arm64_fdt_get_psci_conduit(
        fdt, fdt_bytes, &conduit);
    if (psci_status == NUSANTARA_ARM64_FDT_PSCI_NOT_FOUND)
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_PSCI_NOT_FOUND;
    if (psci_status == NUSANTARA_ARM64_FDT_PSCI_UNSUPPORTED)
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_PSCI_UNSUPPORTED;
    if (psci_status != NUSANTARA_ARM64_FDT_PSCI_OK)
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_FDT;

    if (!nusantara_arm64_fdt_enumerate_cpus(
            fdt, fdt_bytes, cpu_scratch, cpu_capacity, &cpu_count))
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_CPU_CAPACITY;

    plan_status = nusantara_arm64_secondary_cpu_plan_build(
        cpu_scratch, cpu_count, boot_mpidr, conduit,
        output, output_capacity, output_count);
    if (plan_status == NUSANTARA_ARM64_CPU_PLAN_CAPACITY)
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_PLAN_CAPACITY;
    if (plan_status == NUSANTARA_ARM64_CPU_PLAN_INVALID_TOPOLOGY ||
        plan_status == NUSANTARA_ARM64_CPU_PLAN_BOOT_CPU_NOT_FOUND)
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_TOPOLOGY;
    if (plan_status != NUSANTARA_ARM64_CPU_PLAN_OK) {
        *output_count = 0u;
        return NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_ARGUMENT;
    }

    *conduit_out = conduit;
    return NUSANTARA_ARM64_SECONDARY_DISCOVERY_OK;
}
