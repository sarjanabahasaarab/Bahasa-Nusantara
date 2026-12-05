/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "secondary-cpu-discovery-plan.h"

int main(void)
{
    uint8_t invalid_fdt[40] = {0};
    nusantara_arm64_fdt_cpu_t cpus[4];
    nusantara_arm64_secondary_cpu_candidate_t output[2] = {
        { UINT64_C(0xfeed) }, { UINT64_C(0xbeef) }
    };
    size_t count = 77u;
    nusantara_arm64_psci_conduit_t conduit =
        NUSANTARA_ARM64_PSCI_CONDUIT_SMC;

    assert(nusantara_arm64_secondary_cpu_plan_from_fdt(
        0, sizeof(invalid_fdt), 0u, cpus, 4u, output, 2u,
        &count, &conduit) ==
        NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_ARGUMENT);
    assert(count == 0u);
    assert(output[0].target_mpidr == UINT64_C(0xfeed));
    assert(conduit == NUSANTARA_ARM64_PSCI_CONDUIT_SMC);

    count = 77u;
    assert(nusantara_arm64_secondary_cpu_plan_from_fdt(
        invalid_fdt, sizeof(invalid_fdt), 0u, cpus, 4u, output, 2u,
        &count, &conduit) ==
        NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_FDT);
    assert(count == 0u);
    assert(output[0].target_mpidr == UINT64_C(0xfeed));
    assert(conduit == NUSANTARA_ARM64_PSCI_CONDUIT_SMC);

    assert(nusantara_arm64_secondary_cpu_plan_from_fdt(
        invalid_fdt, sizeof(invalid_fdt), 0u, cpus, 4u, 0, 1u,
        &count, &conduit) ==
        NUSANTARA_ARM64_SECONDARY_DISCOVERY_INVALID_ARGUMENT);
    puts("Phase 201: FDT secondary CPU discovery plan: PASS");
    return 0;
}
