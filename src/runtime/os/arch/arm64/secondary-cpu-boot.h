/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_CPU_BOOT_H
#define NUSANTARA_ARM64_SECONDARY_CPU_BOOT_H

#include "fdt-boot-plan.h"
#include "secondary-cpu-launch.h"

typedef struct nusantara_arm64_secondary_cpu_boot_storage {
    nusantara_arm64_fdt_cpu_t *cpu_scratch;
    size_t cpu_capacity;
    nusantara_arm64_secondary_cpu_candidate_t *candidate_scratch;
    size_t candidate_capacity;
    nusantara_arm64_fdt_gicv3_region_t *redistributor_scratch;
    size_t redistributor_scratch_capacity;
    nusantara_arm64_secondary_cpu_resources_t *resources;
    nusantara_arm64_secondary_cpu_launch_binding_t *bindings;
    nusantara_arm64_secondary_cpu_start_request_t *request_scratch;
    size_t request_capacity;
    nusantara_arm64_secondary_cpu_candidate_t *secondary_cpus;
    size_t secondary_cpu_capacity;
    nusantara_arm64_fdt_gicv3_region_t *redistributor_regions;
    size_t redistributor_capacity;
} nusantara_arm64_secondary_cpu_boot_storage_t;

typedef struct nusantara_arm64_secondary_cpu_boot_result {
    nusantara_arm64_fdt_boot_plan_t plan;
    nusantara_arm64_secondary_cpu_launch_result_t launch;
    nusantara_arm64_fdt_boot_plan_status_t discovery_status;
    nusantara_arm64_secondary_cpu_launch_status_t launch_status;
} nusantara_arm64_secondary_cpu_boot_result_t;

typedef enum nusantara_arm64_secondary_cpu_boot_status {
    NUSANTARA_ARM64_SECONDARY_CPU_BOOT_OK = 0,
    NUSANTARA_ARM64_SECONDARY_CPU_BOOT_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_CPU_BOOT_DISCOVERY_FAILED,
    NUSANTARA_ARM64_SECONDARY_CPU_BOOT_LAUNCH_FAILED
} nusantara_arm64_secondary_cpu_boot_status_t;

/*
 * Compose FDT CPU/PSCI/GIC discovery and the existing bounded secondary
 * launch coordinator. Every buffer, stack, descriptor address, and cache
 * publication callback remains caller/platform-owned. No memory is allocated
 * and no physical-to-virtual translation is guessed here.
 *
 * Discovery completes before any resource slot is prepared or PSCI CPU_ON
 * is issued. If launch partially succeeds, already released CPUs and their
 * resources must remain valid; result reports prepared/accepted/online counts.
 * ONLINE still means per-CPU bootstrap only, not GIC-local or scheduler-ready.
 *
 * This is an integration API; boot-main does not call it yet.
 */
nusantara_arm64_secondary_cpu_boot_status_t
nusantara_arm64_secondary_cpu_boot_from_fdt(
    const void *fdt, size_t fdt_bytes, uint64_t boot_mpidr,
    const nusantara_arm64_secondary_cpu_boot_storage_t *storage,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    uint32_t poll_limit,
    nusantara_arm64_secondary_cpu_boot_result_t *result);

#endif
