/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_GICV3_SECONDARY_BATCH_H
#define NUSANTARA_ARM64_GICV3_SECONDARY_BATCH_H

#include <stddef.h>
#include <stdint.h>
#include "gicv3-secondary.h"
#include "secondary-boot.h"

typedef struct nusantara_gicv3_secondary_batch_item {
    const nusantara_arm64_secondary_boot_t *boot;
    nusantara_gicv3_t *output;
} nusantara_gicv3_secondary_batch_item_t;

/*
 * Platform dispatcher must execute the supplied GIC initialization operation
 * on the PE identified by target_mpidr, synchronously, and return only after
 * it completes. The operation performs the existing GICR discovery/wake and
 * local CPU-interface setup on that PE.
 */
typedef nusantara_gicv3_status_t (*nusantara_gicv3_secondary_dispatch_fn)(
    void *context, uint64_t target_mpidr,
    const nusantara_gicv3_t *primary,
    uintptr_t redistributor_region_base,
    uintptr_t redistributor_region_size,
    nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_t *secondary_output);

typedef enum nusantara_gicv3_secondary_batch_status {
    NUSANTARA_GICV3_SECONDARY_BATCH_OK = 0,
    NUSANTARA_GICV3_SECONDARY_BATCH_INVALID_ARGUMENT,
    NUSANTARA_GICV3_SECONDARY_BATCH_CPU_NOT_ONLINE,
    NUSANTARA_GICV3_SECONDARY_BATCH_DUPLICATE_CPU,
    NUSANTARA_GICV3_SECONDARY_BATCH_DUPLICATE_OUTPUT,
    NUSANTARA_GICV3_SECONDARY_BATCH_INIT_FAILED
} nusantara_gicv3_secondary_batch_status_t;

/*
 * Preflight all ONLINE descriptors and output slots before dispatching any
 * local GIC initialization. Each result is built in temporary storage and
 * committed only on success. On a later failure, completed prefix outputs
 * remain valid and initialized_count reports that prefix.
 *
 * The dispatcher is a platform execution primitive, not an IPI implementation.
 * This routine does not itself send SGIs, install handlers, or start scheduling.
 */
nusantara_gicv3_secondary_batch_status_t
nusantara_gicv3_secondary_cpu_batch_init(
    const nusantara_gicv3_t *primary,
    uintptr_t redistributor_region_base,
    uintptr_t redistributor_region_size,
    const nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_secondary_dispatch_fn dispatch, void *dispatch_context,
    const nusantara_gicv3_secondary_batch_item_t *items, size_t count,
    size_t *initialized_count, size_t *failed_index);

#endif
