/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "secondary-cpu-boot.h"

static int64_t unused_psci_transport(
    void *context, nusantara_arm64_psci_conduit_t conduit,
    uint32_t function_id, uint64_t arg0, uint64_t arg1, uint64_t arg2)
{
    (void)context;
    (void)conduit;
    (void)function_id;
    (void)arg0;
    (void)arg1;
    (void)arg2;
    return -1;
}

int main(void)
{
    uint8_t invalid_fdt[40] = {0};
    nusantara_arm64_fdt_cpu_t cpus[4];
    nusantara_arm64_secondary_cpu_candidate_t candidate_scratch[4];
    nusantara_arm64_fdt_gicv3_region_t redist_scratch[2];
    nusantara_arm64_secondary_cpu_resources_t resources[4];
    nusantara_arm64_secondary_cpu_launch_binding_t bindings[4];
    nusantara_arm64_secondary_cpu_start_request_t requests[4];
    nusantara_arm64_secondary_cpu_candidate_t secondary[4];
    nusantara_arm64_fdt_gicv3_region_t redistributors[2];
    nusantara_arm64_secondary_cpu_boot_storage_t storage = {
        cpus, 4u, candidate_scratch, 4u, redist_scratch, 2u,
        resources, bindings, requests, 4u, secondary, 4u,
        redistributors, 2u
    };
    nusantara_arm64_secondary_cpu_boot_result_t result;
    memset(&result, 0xa5, sizeof(result));

    assert(nusantara_arm64_secondary_cpu_boot_from_fdt(
        invalid_fdt, sizeof(invalid_fdt), 0u, &storage,
        unused_psci_transport,
        0, 8u, &result) ==
        NUSANTARA_ARM64_SECONDARY_CPU_BOOT_DISCOVERY_FAILED);
    assert(result.discovery_status ==
        NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_FDT);
    assert(result.launch.prepared_count == 0u);
    assert(result.launch.accepted_count == 0u);
    assert(result.launch.online_count == 0u);
    assert(result.launch.failed_index == SIZE_MAX);

    assert(nusantara_arm64_secondary_cpu_boot_from_fdt(
        invalid_fdt, sizeof(invalid_fdt), 0u, &storage,
        0, 0, 8u, &result) ==
        NUSANTARA_ARM64_SECONDARY_CPU_BOOT_INVALID_ARGUMENT);
    assert(result.launch.prepared_count == 0u);
    return 0;
}
