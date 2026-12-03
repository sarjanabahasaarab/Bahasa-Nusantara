/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-services.h"

nusantara_arm64_secondary_cpu_services_status_t
nusantara_arm64_secondary_cpu_services_init(
    const nusantara_gicv3_t *primary_gic,
    uintptr_t redistributor_region_base,
    uintptr_t redistributor_region_size,
    nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_secondary_dispatch_fn dispatch, void *dispatch_context,
    const nusantara_arm64_secondary_cpu_services_item_t *items,
    size_t count,
    const nusantara_arm64_secondary_cpu_services_storage_t *storage,
    size_t *initialized_count, size_t *failed_index)
{
    size_t gic_initialized = 0u;
    size_t gic_failed = SIZE_MAX;
    nusantara_gicv3_secondary_batch_status_t gic_status;

    if (initialized_count != 0)
        *initialized_count = 0u;
    if (failed_index != 0)
        *failed_index = SIZE_MAX;

    if (primary_gic == 0 || items == 0 || count == 0u ||
        storage == 0 || storage->gic_items == 0 ||
        storage->gic_item_capacity < count ||
        initialized_count == 0 || failed_index == 0 ||
        read64 == 0 || cpu_interface == 0 || dispatch == 0 ||
        redistributor_region_base == 0u ||
        redistributor_region_size == 0u)
        return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_INVALID_ARGUMENT;

    /* Preflight the complete batch before any target-PE dispatch. */
    for (size_t i = 0u; i < count; ++i) {
        const nusantara_arm64_secondary_cpu_services_item_t *item =
            &items[i];
        if (item->boot == 0 || item->gic == 0 || item->mailbox == 0 ||
            nusantara_arm64_secondary_get_state(item->boot) !=
                NUSANTARA_ARM64_SECONDARY_ONLINE ||
            item->boot->target_mpidr == UINT64_MAX) {
            *failed_index = i;
            return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_CPU_NOT_ONLINE;
        }
        if (((uintptr_t)item->mailbox & 63u) != 0u ||
            (item->boot->target_mpidr &
             ~NUSANTARA_GICV3_AFFINITY_ROUTE_MASK) != 0u) {
            *failed_index = i;
            return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_INVALID_MAILBOX;
        }
        if (item->mailbox->ready != 0u ||
            item->mailbox->magic != 0u) {
            *failed_index = i;
            return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_INVALID_MAILBOX;
        }
        for (size_t j = 0u; j < i; ++j) {
            if (item->boot->target_mpidr ==
                    items[j].boot->target_mpidr ||
                item->gic == items[j].gic ||
                item->mailbox == items[j].mailbox ||
                item->boot->logical_id == items[j].boot->logical_id) {
                *failed_index = i;
                return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_DUPLICATE;
            }
        }
        storage->gic_items[i].boot = item->boot;
        storage->gic_items[i].output = item->gic;
    }

    gic_status = nusantara_gicv3_secondary_cpu_batch_init(
        primary_gic, redistributor_region_base, redistributor_region_size,
        read64, read64_context, cpu_interface, dispatch, dispatch_context,
        storage->gic_items, count, &gic_initialized, &gic_failed);
    if (gic_status != NUSANTARA_GICV3_SECONDARY_BATCH_OK) {
        *failed_index = gic_failed;
        return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_GIC_FAILED;
    }

    for (size_t i = 0u; i < count; ++i) {
        if (nusantara_arm64_ipi_mailbox_init(
                items[i].mailbox, items[i].boot->logical_id,
                items[i].boot->target_mpidr) != NUSANTARA_ARM64_IPI_OK) {
            *failed_index = i;
            return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_MAILBOX_FAILED;
        }
        ++*initialized_count;
    }
    return NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_OK;
}
