/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_H
#define NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_H

#include "gicv3-secondary-batch.h"
#include "ipi.h"

typedef struct nusantara_arm64_secondary_cpu_services_item {
    const nusantara_arm64_secondary_boot_t *boot;
    nusantara_gicv3_t *gic;
    nusantara_arm64_ipi_mailbox_t *mailbox;
} nusantara_arm64_secondary_cpu_services_item_t;

typedef struct nusantara_arm64_secondary_cpu_services_storage {
    nusantara_gicv3_secondary_batch_item_t *gic_items;
    size_t gic_item_capacity;
} nusantara_arm64_secondary_cpu_services_storage_t;

typedef enum nusantara_arm64_secondary_cpu_services_status {
    NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_OK = 0,
    NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_CPU_NOT_ONLINE,
    NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_INVALID_MAILBOX,
    NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_DUPLICATE,
    NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_GIC_FAILED,
    NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_MAILBOX_FAILED
} nusantara_arm64_secondary_cpu_services_status_t;

/*
 * Bring already-ONLINE secondary PEs to GIC-local and IPI-mailbox readiness.
 * The dispatcher must execute GIC local initialization on the target PE and
 * return synchronously. All output objects and scratch storage are caller-owned.
 *
 * The entire descriptor/output/mailbox batch is validated before dispatch.
 * Mailboxes are initialized only after every GIC dispatch succeeds. If GIC
 * initialization fails part-way, completed GIC outputs remain valid and
 * initialized_count reports only CPUs whose GIC and mailbox are both ready.
 *
 * This does not install an SGI exception handler, start a scheduler, or prove
 * cross-PE execution unless the platform dispatcher really provides it.
 */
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
    size_t *initialized_count, size_t *failed_index);

#endif
