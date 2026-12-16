/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-plan.h"
nusantara_arm64_secondary_cpu_plan_status_t nusantara_arm64_secondary_cpu_plan_build(
 const nusantara_arm64_fdt_cpu_t *cpus, size_t cpu_count, uint64_t boot_mpidr,
 nusantara_arm64_psci_conduit_t conduit, nusantara_arm64_secondary_cpu_candidate_t *output,
 size_t output_capacity, size_t *output_count)
{
 size_t i, eligible = 0u; int boot_found = 0;
 if (output_count != 0) *output_count = 0u;
 if (cpus == 0 || cpu_count == 0u || output_count == 0 ||
     (output_capacity != 0u && output == 0))
  return NUSANTARA_ARM64_CPU_PLAN_INVALID_ARGUMENT;
 if (conduit != NUSANTARA_ARM64_PSCI_CONDUIT_HVC &&
     conduit != NUSANTARA_ARM64_PSCI_CONDUIT_SMC)
  return NUSANTARA_ARM64_CPU_PLAN_INVALID_CONDUIT;
 for (i = 0u; i < cpu_count; ++i) {
  size_t j;
  if (cpus[i].enabled > 1u || cpus[i].psci > 1u)
   return NUSANTARA_ARM64_CPU_PLAN_INVALID_TOPOLOGY;
  for (j = i + 1u; j < cpu_count; ++j)
   if (cpus[i].mpidr == cpus[j].mpidr)
    return NUSANTARA_ARM64_CPU_PLAN_INVALID_TOPOLOGY;
  if (cpus[i].mpidr == boot_mpidr) {
   if (boot_found) return NUSANTARA_ARM64_CPU_PLAN_BOOT_CPU_NOT_FOUND;
   boot_found = 1;
  }
  if (cpus[i].mpidr != boot_mpidr && cpus[i].enabled != 0u && cpus[i].psci != 0u)
   ++eligible;
 }
 if (!boot_found) return NUSANTARA_ARM64_CPU_PLAN_BOOT_CPU_NOT_FOUND;
 if (eligible > output_capacity && output_capacity != 0u)
  return NUSANTARA_ARM64_CPU_PLAN_CAPACITY;
 if (output_capacity == 0u) {
  *output_count = eligible;
  return NUSANTARA_ARM64_CPU_PLAN_OK;
 }
 eligible = 0u;
 for (i = 0u; i < cpu_count; ++i)
  if (cpus[i].mpidr != boot_mpidr && cpus[i].enabled != 0u && cpus[i].psci != 0u) {
   output[eligible++].target_mpidr = cpus[i].mpidr;
  }
 *output_count = eligible;
 return NUSANTARA_ARM64_CPU_PLAN_OK;
}
