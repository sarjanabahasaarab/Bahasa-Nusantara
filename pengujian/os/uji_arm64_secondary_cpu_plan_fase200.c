/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdio.h>
#include "secondary-cpu-plan.h"
int main(void) {
 const nusantara_arm64_fdt_cpu_t cpus[] = {
  { .mpidr=0u, .enabled=1u, .psci=0u }, { .mpidr=1u, .enabled=1u, .psci=1u },
  { .mpidr=2u, .enabled=0u, .psci=1u }, { .mpidr=3u, .enabled=1u, .psci=0u },
  { .mpidr=4u, .enabled=1u, .psci=1u }
 };
 nusantara_arm64_secondary_cpu_candidate_t out[2] = {{0u},{0u}};
 size_t count=99u;
 assert(nusantara_arm64_secondary_cpu_plan_build(cpus,5u,0u,NUSANTARA_ARM64_PSCI_CONDUIT_HVC,out,2u,&count)==NUSANTARA_ARM64_CPU_PLAN_OK);
 assert(count==2u && out[0].target_mpidr==1u && out[1].target_mpidr==4u);
 out[0].target_mpidr=77u; count=99u;
 assert(nusantara_arm64_secondary_cpu_plan_build(cpus,5u,0u,NUSANTARA_ARM64_PSCI_CONDUIT_SMC,out,1u,&count)==NUSANTARA_ARM64_CPU_PLAN_CAPACITY);
 assert(count==0u && out[0].target_mpidr==77u);
 assert(nusantara_arm64_secondary_cpu_plan_build(cpus,5u,9u,NUSANTARA_ARM64_PSCI_CONDUIT_HVC,out,2u,&count)==NUSANTARA_ARM64_CPU_PLAN_BOOT_CPU_NOT_FOUND && count==0u);
 assert(nusantara_arm64_secondary_cpu_plan_build(cpus,5u,0u,(nusantara_arm64_psci_conduit_t)0,out,2u,&count)==NUSANTARA_ARM64_CPU_PLAN_INVALID_CONDUIT && count==0u);
 assert(nusantara_arm64_secondary_cpu_plan_build(cpus,0u,0u,NUSANTARA_ARM64_PSCI_CONDUIT_HVC,out,2u,&count)==NUSANTARA_ARM64_CPU_PLAN_INVALID_ARGUMENT && count==0u);
 assert(nusantara_arm64_secondary_cpu_plan_build(cpus,5u,0u,NUSANTARA_ARM64_PSCI_CONDUIT_HVC,0,0u,&count)==NUSANTARA_ARM64_CPU_PLAN_OK && count==2u);

 {
  nusantara_arm64_fdt_cpu_t duplicate[2] = {
   { .mpidr=0u, .enabled=1u, .psci=0u },
   { .mpidr=0u, .enabled=1u, .psci=1u }
  };
  assert(nusantara_arm64_secondary_cpu_plan_build(duplicate,2u,0u,
   NUSANTARA_ARM64_PSCI_CONDUIT_HVC,out,2u,&count)==
   NUSANTARA_ARM64_CPU_PLAN_INVALID_TOPOLOGY);
  assert(count==0u);
  duplicate[1].mpidr=1u; duplicate[1].enabled=2u;
  assert(nusantara_arm64_secondary_cpu_plan_build(duplicate,2u,0u,
   NUSANTARA_ARM64_PSCI_CONDUIT_HVC,out,2u,&count)==
   NUSANTARA_ARM64_CPU_PLAN_INVALID_TOPOLOGY);
  assert(count==0u);
 }
 puts("Phase 200: bounded secondary CPU plan: PASS"); return 0;
}
