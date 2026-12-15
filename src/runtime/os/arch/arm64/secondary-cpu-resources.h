/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_CPU_RESOURCES_H
#define NUSANTARA_ARM64_SECONDARY_CPU_RESOURCES_H

#include <stddef.h>
#include <stdint.h>
#include "secondary-boot.h"
#include "secondary-cpu-plan.h"

typedef struct nusantara_arm64_secondary_cpu_resources {
    uint32_t logical_id;
    nusantara_arm64_secondary_boot_t *boot;
    nusantara_arm64_percpu_t *percpu;
    uintptr_t boot_stack_base;
    size_t boot_stack_size;
    uintptr_t exception_stack_base;
    size_t exception_stack_size;
    void *exception_router;
    void *irq_scheduler;
    void *syscall_service;
} nusantara_arm64_secondary_cpu_resources_t;

typedef enum nusantara_arm64_secondary_resources_status {
    NUSANTARA_ARM64_SECONDARY_RESOURCES_OK = 0,
    NUSANTARA_ARM64_SECONDARY_RESOURCES_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_RESOURCES_INVALID_CANDIDATE,
    NUSANTARA_ARM64_SECONDARY_RESOURCES_INVALID_STORAGE,
    NUSANTARA_ARM64_SECONDARY_RESOURCES_OVERLAPPING_STORAGE,
    NUSANTARA_ARM64_SECONDARY_RESOURCES_PREPARE_FAILED
} nusantara_arm64_secondary_resources_status_t;

/*
 * Preflight and prepare one caller-owned resource bundle per planned CPU.
 * All descriptors/per-CPU slots must be zero-initialized and unused.
 * Stack ranges are half-open [base, base + size), 16-byte aligned, and
 * pairwise disjoint. The function validates the complete batch before
 * writing any slot. prepared_count reports the successfully committed prefix
 * if an unexpected component preparation failure occurs.
 *
 * This does not allocate memory, publish cache lines, invoke PSCI CPU_ON,
 * initialize GIC, or mark a CPU online. The caller owns mapping, lifetime,
 * cache coherency, and physical-address suitability.
 */
nusantara_arm64_secondary_resources_status_t
nusantara_arm64_secondary_cpu_resources_prepare(
    const nusantara_arm64_secondary_cpu_candidate_t *candidates,
    const nusantara_arm64_secondary_cpu_resources_t *resources,
    size_t count, size_t *prepared_count);

#endif
