/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_BOOT_PLAN_H
#define NUSANTARA_ARM64_FDT_BOOT_PLAN_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-cpus.h"
#include "fdt-gicv3.h"
#include "psci.h"
#include "secondary-cpu-plan.h"

typedef enum nusantara_arm64_fdt_boot_plan_status {
    NUSANTARA_ARM64_FDT_BOOT_PLAN_OK = 0,
    NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_FDT,
    NUSANTARA_ARM64_FDT_BOOT_PLAN_PSCI_UNAVAILABLE,
    NUSANTARA_ARM64_FDT_BOOT_PLAN_CPU_DISCOVERY_FAILED,
    NUSANTARA_ARM64_FDT_BOOT_PLAN_GICV3_UNAVAILABLE,
    NUSANTARA_ARM64_FDT_BOOT_PLAN_CAPACITY
} nusantara_arm64_fdt_boot_plan_status_t;

typedef struct nusantara_arm64_fdt_boot_plan {
    uint64_t distributor_base;
    uint64_t distributor_length;
    size_t secondary_cpu_count;
    size_t redistributor_region_count;
    nusantara_arm64_psci_conduit_t psci_conduit;
} nusantara_arm64_fdt_boot_plan_t;

/*
 * Compose CPU topology, PSCI conduit, and GICv3 physical regions into a
 * validated boot plan. All buffers are caller-owned. Scratch buffers stage
 * intermediate results so published arrays and plan are changed only after
 * every discovery step succeeds. No MMIO mapping/access, CPU_ON, allocation,
 * cache maintenance, or CPU state transition occurs.
 */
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
    nusantara_arm64_fdt_boot_plan_t *plan);
#endif
