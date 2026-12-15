/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-gicv3-secondary-batch.h"

typedef struct fdt_gicv3_dispatch_context {
    const nusantara_arm64_fdt_gicv3_region_t *regions;
    size_t region_count;
    nusantara_gicv3_secondary_dispatch_fn dispatch;
    void *dispatch_context;
} fdt_gicv3_dispatch_context_t;

static nusantara_gicv3_status_t dispatch_across_regions(
    void *opaque, uint64_t target_mpidr, const nusantara_gicv3_t *primary,
    uintptr_t ignored_base, uintptr_t ignored_size,
    nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_t *secondary_output)
{
    fdt_gicv3_dispatch_context_t *context =
        (fdt_gicv3_dispatch_context_t *)opaque;
    (void)ignored_base;
    (void)ignored_size;

    for (size_t i = 0u; i < context->region_count; ++i) {
        const nusantara_arm64_fdt_gicv3_region_t *region =
            &context->regions[i];
        const nusantara_gicv3_status_t status = context->dispatch(
            context->dispatch_context, target_mpidr, primary,
            (uintptr_t)region->base, (uintptr_t)region->length,
            read64, read64_context, cpu_interface, secondary_output);
        if (status == NUSANTARA_GICV3_OK)
            return status;
        if (status != NUSANTARA_GICV3_REDISTRIBUTOR_NOT_FOUND)
            return status;
    }
    return NUSANTARA_GICV3_REDISTRIBUTOR_NOT_FOUND;
}

nusantara_gicv3_secondary_batch_status_t
nusantara_arm64_fdt_gicv3_secondary_cpu_batch_init(
    const nusantara_gicv3_t *primary,
    const nusantara_arm64_fdt_gicv3_region_t *redistributor_regions,
    size_t redistributor_region_count,
    nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_secondary_dispatch_fn dispatch, void *dispatch_context,
    const nusantara_gicv3_secondary_batch_item_t *items, size_t count,
    size_t *initialized_count, size_t *failed_index)
{
    fdt_gicv3_dispatch_context_t context;
    if (initialized_count != 0)
        *initialized_count = 0u;
    if (failed_index != 0)
        *failed_index = SIZE_MAX;

    if (primary == 0 || primary->distributor_ready == 0u ||
        redistributor_regions == 0 || redistributor_region_count == 0u ||
        read64 == 0 || cpu_interface == 0 || dispatch == 0 || items == 0 ||
        count == 0u || initialized_count == 0 || failed_index == 0)
        return NUSANTARA_GICV3_SECONDARY_BATCH_INVALID_ARGUMENT;

    /* Reject the complete FDT region list before any per-CPU side effect. */
    for (size_t i = 0u; i < redistributor_region_count; ++i) {
        const nusantara_arm64_fdt_gicv3_region_t *region =
            &redistributor_regions[i];
        if (region->base == 0u || region->length < NUSANTARA_GICR_FRAME_BYTES ||
            (region->base & 0xffffu) != 0u ||
            region->base > UINTPTR_MAX || region->length > UINTPTR_MAX ||
            region->length > UINTPTR_MAX - (uintptr_t)region->base)
            return NUSANTARA_GICV3_SECONDARY_BATCH_INVALID_ARGUMENT;
    }

    context.regions = redistributor_regions;
    context.region_count = redistributor_region_count;
    context.dispatch = dispatch;
    context.dispatch_context = dispatch_context;

    /*
     * The legacy batch API requires one nonzero region. The adapter ignores
     * that placeholder and searches the complete validated FDT region list.
     */
    return nusantara_gicv3_secondary_cpu_batch_init(
        primary, (uintptr_t)redistributor_regions[0].base,
        (uintptr_t)redistributor_regions[0].length, read64, read64_context,
        cpu_interface, dispatch_across_regions, &context, items, count,
        initialized_count, failed_index);
}
