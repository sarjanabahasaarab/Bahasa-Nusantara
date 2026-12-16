/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "fdt-boot-plan.h"

int main(void)
{
    uint8_t invalid_fdt[40] = {0};
    nusantara_arm64_fdt_cpu_t cpus[2];
    nusantara_arm64_secondary_cpu_candidate_t candidate_scratch[2];
    nusantara_arm64_fdt_gicv3_region_t redist_scratch[2];
    nusantara_arm64_secondary_cpu_candidate_t output[2] = {
        { UINT64_C(0xfeed) }, { UINT64_C(0xbeef) }
    };
    nusantara_arm64_fdt_gicv3_region_t redist_output[2] = {
        { UINT64_C(0x1111), UINT64_C(0x2222) },
        { UINT64_C(0x3333), UINT64_C(0x4444) }
    };
    nusantara_arm64_fdt_boot_plan_t plan = {
        UINT64_C(0xaaaa), UINT64_C(0xbbbb), 7u, 8u,
        NUSANTARA_ARM64_PSCI_CONDUIT_SMC
    };
    nusantara_arm64_fdt_boot_plan_t before = plan;

    assert(nusantara_arm64_fdt_build_secondary_boot_plan(
        invalid_fdt, sizeof(invalid_fdt), 0u,
        cpus, 2u, candidate_scratch, 2u, redist_scratch, 2u,
        output, 2u, redist_output, 2u, &plan) ==
        NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_FDT);
    assert(plan.distributor_base == before.distributor_base);
    assert(plan.distributor_length == before.distributor_length);
    assert(plan.secondary_cpu_count == before.secondary_cpu_count);
    assert(plan.redistributor_region_count == before.redistributor_region_count);
    assert(plan.psci_conduit == before.psci_conduit);
    assert(output[0].target_mpidr == UINT64_C(0xfeed));
    assert(output[1].target_mpidr == UINT64_C(0xbeef));
    assert(redist_output[0].base == UINT64_C(0x1111));
    assert(redist_output[1].base == UINT64_C(0x3333));

    /* A zero-capacity public CPU output may use a NULL output pointer. */
    assert(nusantara_arm64_fdt_build_secondary_boot_plan(
        invalid_fdt, sizeof(invalid_fdt), 0u,
        cpus, 2u, candidate_scratch, 2u, redist_scratch, 2u,
        0, 0u, redist_output, 2u, &plan) ==
        NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_FDT);

    assert(nusantara_arm64_fdt_build_secondary_boot_plan(
        0, sizeof(invalid_fdt), 0u,
        cpus, 2u, candidate_scratch, 2u, redist_scratch, 2u,
        output, 2u, redist_output, 2u, &plan) ==
        NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_ARGUMENT);
    return 0;
}
