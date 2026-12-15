/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_CPU_DISCOVERY_PLAN_H
#define NUSANTARA_ARM64_SECONDARY_CPU_DISCOVERY_PLAN_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-cpus.h"
#include "psci.h"
#include "secondary-cpu-plan.h"

typedef enum nusantara_arm64_secondary_discovery_status {
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_OK = 0,
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_FDT,
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_CPU_CAPACITY,
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_PSCI_NOT_FOUND,
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_PSCI_UNSUPPORTED,
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_TOPOLOGY,
    NUSANTARA_ARM64_SECONDARY_DISCOVERY_PLAN_CAPACITY
} nusantara_arm64_secondary_discovery_status_t;

/*
 * Compose FDT CPU enumeration, PSCI conduit discovery and candidate planning.
 * All storage is caller-owned. No allocation, CPU_ON, cache operation, or
 * hardware state change occurs. output_count is zero on every failure;
 * output and conduit_out are written only after the complete plan succeeds.
 * For a count-only query, pass output=NULL and output_capacity=0.
 */
nusantara_arm64_secondary_discovery_status_t
nusantara_arm64_secondary_cpu_plan_from_fdt(
    const void *fdt, size_t fdt_bytes, uint64_t boot_mpidr,
    nusantara_arm64_fdt_cpu_t *cpu_scratch, size_t cpu_capacity,
    nusantara_arm64_secondary_cpu_candidate_t *output,
    size_t output_capacity, size_t *output_count,
    nusantara_arm64_psci_conduit_t *conduit_out);
#endif
