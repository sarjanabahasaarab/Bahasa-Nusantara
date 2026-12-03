/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_GICV3_SECONDARY_BATCH_H
#define NUSANTARA_ARM64_FDT_GICV3_SECONDARY_BATCH_H

#include <stddef.h>
#include <stdint.h>
#include "fdt-gicv3.h"
#include "gicv3-secondary-batch.h"

/*
 * Run the existing per-CPU GICv3 batch initializer against every GICR region
 * discovered from the same enabled FDT GICv3 node. A CPU is dispatched until
 * one region contains its full MPIDR affinity; NOT_FOUND advances to the
 * next region, while malformed/truncated regions and hardware errors fail.
 *
 * All region descriptors are validated before any CPU dispatch. The platform
 * dispatcher must execute synchronously on target_mpidr. This coordinator
 * does not initialize the shared GIC distributor or start a scheduler.
 */
nusantara_gicv3_secondary_batch_status_t
nusantara_arm64_fdt_gicv3_secondary_cpu_batch_init(
    const nusantara_gicv3_t *primary,
    const nusantara_arm64_fdt_gicv3_region_t *redistributor_regions,
    size_t redistributor_region_count,
    nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_secondary_dispatch_fn dispatch, void *dispatch_context,
    const nusantara_gicv3_secondary_batch_item_t *items, size_t count,
    size_t *initialized_count, size_t *failed_index);

#endif
