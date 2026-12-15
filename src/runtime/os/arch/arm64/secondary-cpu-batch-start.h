/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_CPU_BATCH_START_H
#define NUSANTARA_ARM64_SECONDARY_CPU_BATCH_START_H

#include <stddef.h>
#include <stdint.h>
#include "secondary-boot.h"

typedef struct nusantara_arm64_secondary_cpu_start_request {
    nusantara_arm64_secondary_boot_t *boot;
    uintptr_t descriptor_phys;
    uintptr_t entry_phys;
    nusantara_arm64_secondary_publish_fn publish;
    void *publish_context;
} nusantara_arm64_secondary_cpu_start_request_t;

typedef enum nusantara_arm64_secondary_batch_start_status {
    NUSANTARA_ARM64_SECONDARY_BATCH_START_OK = 0,
    NUSANTARA_ARM64_SECONDARY_BATCH_START_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_BATCH_START_INVALID_REQUEST,
    NUSANTARA_ARM64_SECONDARY_BATCH_START_DUPLICATE_RESOURCE,
    NUSANTARA_ARM64_SECONDARY_BATCH_START_CPU_FAILED,
    NUSANTARA_ARM64_SECONDARY_BATCH_START_CPU_TIMEOUT,
    NUSANTARA_ARM64_SECONDARY_BATCH_START_BOOTSTRAP_FAILED
} nusantara_arm64_secondary_batch_start_status_t;

/*
 * Validate the complete request list before starting any PE, then start and
 * wait for each CPU sequentially. accepted_count includes CPUs for which PSCI
 * returned success, even if their ONLINE wait later timed out. online_count
 * counts only CPUs whose bootstrap published ONLINE. failed_index is SIZE_MAX
 * on success and identifies the first failed request otherwise.
 *
 * A failure cannot safely roll back CPUs already released by firmware. The
 * caller must keep their descriptors/stacks alive and must not reuse their
 * resources. This API does not initialize GIC or start a scheduler.
 */
nusantara_arm64_secondary_batch_start_status_t
nusantara_arm64_secondary_cpu_batch_start(
    const nusantara_arm64_secondary_cpu_start_request_t *requests,
    size_t count, nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    uint32_t poll_limit, size_t *accepted_count, size_t *online_count,
    size_t *failed_index);

#endif
