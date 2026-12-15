/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-boot-plan.h"
#include "fdt-psci.h"
#include "secondary-cpu-discovery-plan.h"
#include "freestanding/string.h"

nusantara_arm64_fdt_boot_plan_status_t
nusantara_arm64_fdt_build_secondary_boot_plan(
    const void *fdt, size_t fdt_bytes, uint64_t boot_mpidr,
    nusantara_arm64_fdt_cpu_t *cpu_scratch, size_t cpu_capacity,
    nusantara_arm64_secondary_cpu_candidate_t *candidate_scratch,
    size_t candidate_capacity,
    nusantara_arm64_fdt_gicv3_region_t *redistributor_scratch,
    size_t redistributor_scratch_capacity,
    nusantara_arm64_secondary_cpu_candidate_t *secondary_cpus,
    size_t secondary_cpu_capacity,
    nusantara_arm64_fdt_gicv3_region_t *redistributor_regions,
    size_t redistributor_capacity,
    nusantara_arm64_fdt_boot_plan_t *plan)
{
    nusantara_arm64_fdt_boot_plan_t candidate_plan;
    nusantara_arm64_psci_conduit_t conduit;
    nusantara_arm64_fdt_gicv3_t gic;
    nusantara_arm64_fdt_gicv3_result_t gic_status;
    nusantara_arm64_secondary_discovery_status_t cpu_status;
    size_t cpu_count = 0u;

    if (fdt == 0 || fdt_bytes == 0u || cpu_scratch == 0 ||
        cpu_capacity == 0u || candidate_scratch == 0 || candidate_capacity == 0u ||
        (secondary_cpu_capacity != 0u && secondary_cpus == 0) ||
        redistributor_scratch == 0 || redistributor_scratch_capacity == 0u ||
        (redistributor_capacity != 0u && redistributor_regions == 0) ||
        plan == 0)
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_ARGUMENT;

    cpu_status = nusantara_arm64_secondary_cpu_plan_from_fdt(
        fdt, fdt_bytes, boot_mpidr, cpu_scratch, cpu_capacity,
        candidate_scratch, candidate_capacity, &cpu_count, &conduit);
    if (cpu_status == NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_FDT)
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_FDT;
    if (cpu_status == NUSANTARA_ARM64_SECONDARY_DISCOVERY_PSCI_NOT_FOUND ||
        cpu_status == NUSANTARA_ARM64_SECONDARY_DISCOVERY_PSCI_UNSUPPORTED)
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_PSCI_UNAVAILABLE;
    if (cpu_status == NUSANTARA_ARM64_SECONDARY_DISCOVERY_CPU_CAPACITY ||
        cpu_status == NUSANTARA_ARM64_SECONDARY_DISCOVERY_PLAN_CAPACITY)
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_CAPACITY;
    if (cpu_status != NUSANTARA_ARM64_SECONDARY_DISCOVERY_OK)
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_CPU_DISCOVERY_FAILED;
    if (cpu_count > secondary_cpu_capacity ||
        (cpu_count != 0u && secondary_cpus == 0))
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_CAPACITY;

    gic_status = nusantara_arm64_fdt_probe_gicv3(
        fdt, fdt_bytes, redistributor_scratch,
        redistributor_scratch_capacity, &gic);
    if (gic_status == NUSANTARA_ARM64_FDT_GICV3_NOT_FOUND)
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_GICV3_UNAVAILABLE;
    if (gic_status != NUSANTARA_ARM64_FDT_GICV3_VALID)
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_FDT;
    if (gic.redistributor_count > redistributor_capacity ||
        (gic.redistributor_count != 0u && redistributor_regions == 0))
        return NUSANTARA_ARM64_FDT_BOOT_PLAN_CAPACITY;

    candidate_plan.distributor_base = gic.distributor_base;
    candidate_plan.distributor_length = gic.distributor_length;
    candidate_plan.secondary_cpu_count = cpu_count;
    candidate_plan.redistributor_region_count = gic.redistributor_count;
    candidate_plan.psci_conduit = conduit;

    if (cpu_count != 0u)
        memcpy(secondary_cpus, candidate_scratch,
               cpu_count * sizeof(candidate_scratch[0]));
    if (gic.redistributor_count != 0u)
        memcpy(redistributor_regions, redistributor_scratch,
               gic.redistributor_count * sizeof(redistributor_scratch[0]));
    *plan = candidate_plan;
    return NUSANTARA_ARM64_FDT_BOOT_PLAN_OK;
}
