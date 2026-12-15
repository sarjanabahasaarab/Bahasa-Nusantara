/* SPDX-License-Identifier: Apache-2.0 */
#include "gicv3-secondary-batch.h"
#include "freestanding/string.h"

nusantara_gicv3_secondary_batch_status_t
nusantara_gicv3_secondary_cpu_batch_init(
    const nusantara_gicv3_t *primary,
    uintptr_t redistributor_region_base,
    uintptr_t redistributor_region_size,
    const nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_secondary_dispatch_fn dispatch, void *dispatch_context,
    const nusantara_gicv3_secondary_batch_item_t *items, size_t count,
    size_t *initialized_count, size_t *failed_index)
{
    if (initialized_count != 0)
        *initialized_count = 0u;
    if (failed_index != 0)
        *failed_index = SIZE_MAX;

    if (primary == 0 || primary->distributor_ready == 0u ||
        redistributor_region_base == 0u || redistributor_region_size == 0u ||
        read64 == 0 || cpu_interface == 0 || dispatch == 0 ||
        items == 0 || count == 0u || initialized_count == 0 ||
        failed_index == 0)
        return NUSANTARA_GICV3_SECONDARY_BATCH_INVALID_ARGUMENT;

    /* Validate the complete batch before any platform dispatch side effect. */
    for (size_t i = 0u; i < count; ++i) {
        if (items[i].boot == 0 || items[i].output == 0 ||
            nusantara_arm64_secondary_get_state(items[i].boot) !=
                NUSANTARA_ARM64_SECONDARY_ONLINE ||
            items[i].boot->target_mpidr == UINT64_MAX)
            return NUSANTARA_GICV3_SECONDARY_BATCH_CPU_NOT_ONLINE;
        if (items[i].output == primary)
            return NUSANTARA_GICV3_SECONDARY_BATCH_DUPLICATE_OUTPUT;
        for (size_t j = 0u; j < i; ++j) {
            if (items[i].boot->target_mpidr ==
                items[j].boot->target_mpidr)
                return NUSANTARA_GICV3_SECONDARY_BATCH_DUPLICATE_CPU;
            if (items[i].output == items[j].output)
                return NUSANTARA_GICV3_SECONDARY_BATCH_DUPLICATE_OUTPUT;
        }
    }

    for (size_t i = 0u; i < count; ++i) {
        nusantara_gicv3_t candidate;
        memset(&candidate, 0, sizeof(candidate));
        const nusantara_gicv3_status_t status = dispatch(
            dispatch_context, items[i].boot->target_mpidr, primary,
            redistributor_region_base, redistributor_region_size,
            read64, read64_context, cpu_interface, &candidate);
        if (status != NUSANTARA_GICV3_OK) {
            *failed_index = i;
            return NUSANTARA_GICV3_SECONDARY_BATCH_INIT_FAILED;
        }
        if (candidate.distributor_ready == 0u ||
            candidate.redistributor_ready == 0u ||
            candidate.cpu_interface_ready == 0u ||
            candidate.redistributor_base == 0u ||
            candidate.distributor_base != primary->distributor_base) {
            *failed_index = i;
            return NUSANTARA_GICV3_SECONDARY_BATCH_INIT_FAILED;
        }
        *items[i].output = candidate;
        ++*initialized_count;
    }
    return NUSANTARA_GICV3_SECONDARY_BATCH_OK;
}
