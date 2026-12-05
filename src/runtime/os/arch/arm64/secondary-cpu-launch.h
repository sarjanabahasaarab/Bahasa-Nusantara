/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_H
#define NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_H

#include <stddef.h>
#include <stdint.h>
#include "fdt-boot-plan.h"
#include "secondary-cpu-batch-start.h"
#include "secondary-cpu-resources.h"

typedef struct nusantara_arm64_secondary_cpu_launch_binding {
    uintptr_t descriptor_phys;
    uintptr_t entry_phys;
    nusantara_arm64_secondary_publish_fn publish;
    void *publish_context;
} nusantara_arm64_secondary_cpu_launch_binding_t;

typedef struct nusantara_arm64_secondary_cpu_launch_result {
    size_t prepared_count;
    size_t accepted_count;
    size_t online_count;
    size_t failed_index;
    nusantara_arm64_secondary_batch_start_status_t batch_status;
} nusantara_arm64_secondary_cpu_launch_result_t;

typedef enum nusantara_arm64_secondary_cpu_launch_status {
    NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_OK = 0,
    NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_PLAN,
    NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_BINDING,
    NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_CAPACITY,
    NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_RESOURCE_FAILED,
    NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_BATCH_FAILED
} nusantara_arm64_secondary_cpu_launch_status_t;

/*
 * Connect a validated FDT boot plan to caller-owned per-CPU resources and
 * the existing PSCI batch starter. Every physical address and publication
 * callback is supplied by the platform; no VA-to-PA guess is made.
 *
 * The complete binding list is checked before resource slots are modified.
 * Resource preparation itself performs a whole-batch storage preflight.
 * Requests are staged in caller-owned scratch memory. On a start failure,
 * result preserves the prepared/accepted/online prefix; already released
 * CPUs and their storage must remain alive and must not be reused.
 *
 * This function does not map/access GIC MMIO, initialize GIC CPU interfaces,
 * configure interrupts, or make the scheduler SMP-ready. ONLINE means only
 * that the existing per-CPU bootstrap published its ONLINE state.
 */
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
    nusantara_arm64_secondary_cpu_launch_result_t *result);

#endif
