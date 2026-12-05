/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_CPU_PLAN_H
#define NUSANTARA_ARM64_SECONDARY_CPU_PLAN_H
#include <stddef.h>
#include <stdint.h>
#include "fdt-cpus.h"
#include "psci.h"
typedef enum nusantara_arm64_secondary_cpu_plan_status {
 NUSANTARA_ARM64_CPU_PLAN_OK = 0,
 NUSANTARA_ARM64_CPU_PLAN_INVALID_ARGUMENT,
 NUSANTARA_ARM64_CPU_PLAN_INVALID_CONDUIT,
 NUSANTARA_ARM64_CPU_PLAN_BOOT_CPU_NOT_FOUND,
 NUSANTARA_ARM64_CPU_PLAN_CAPACITY,
 NUSANTARA_ARM64_CPU_PLAN_INVALID_TOPOLOGY
} nusantara_arm64_secondary_cpu_plan_status_t;
/* Candidate only: no allocation and no CPU_ON call. */
typedef struct nusantara_arm64_secondary_cpu_candidate { uint64_t target_mpidr; } nusantara_arm64_secondary_cpu_candidate_t;
/* Boot MPIDR must exist. Skip disabled/non-PSCI CPUs. Output changes only on success. */
nusantara_arm64_secondary_cpu_plan_status_t nusantara_arm64_secondary_cpu_plan_build(
 const nusantara_arm64_fdt_cpu_t *cpus, size_t cpu_count, uint64_t boot_mpidr,
 nusantara_arm64_psci_conduit_t conduit, nusantara_arm64_secondary_cpu_candidate_t *output,
 size_t output_capacity, size_t *output_count);
#endif
