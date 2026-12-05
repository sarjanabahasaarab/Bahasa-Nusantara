/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_BOOT_H
#define NUSANTARA_ARM64_SECONDARY_BOOT_H

#include "percpu.h"
#include "psci.h"
#include <stdint.h>

#define NUSANTARA_ARM64_SECONDARY_BOOT_MAGIC UINT64_C(0x4e55534153454342)
#define NUSANTARA_ARM64_SECONDARY_BOOT_VERSION 1u

typedef enum nusantara_arm64_secondary_state {
    NUSANTARA_ARM64_SECONDARY_EMPTY = 0,
    NUSANTARA_ARM64_SECONDARY_PREPARED = 1,
    NUSANTARA_ARM64_SECONDARY_ENTERED = 2,
    NUSANTARA_ARM64_SECONDARY_ONLINE = 3,
    NUSANTARA_ARM64_SECONDARY_FAILED = 4
} nusantara_arm64_secondary_state_t;

/*
 * Shared primary/secondary handoff. Keep stack_top at byte offset 24:
 * secondary-entry.S loads it before entering C. The whole object is
 * cache-line aligned to keep the publication state isolated.
 */
typedef struct nusantara_arm64_secondary_boot {
    _Alignas(64) uint64_t magic;
    uint32_t version;
    uint32_t logical_id;
    uint64_t target_mpidr;
    uintptr_t stack_top;
    nusantara_arm64_percpu_t *percpu;
    uint32_t state;
    uint32_t reserved;
} nusantara_arm64_secondary_boot_t;

nusantara_arm64_secondary_state_t nusantara_arm64_secondary_prepare(
    nusantara_arm64_secondary_boot_t *boot, uint32_t logical_id,
    uint64_t target_mpidr, uintptr_t stack_top,
    nusantara_arm64_percpu_t *percpu);

nusantara_arm64_secondary_state_t nusantara_arm64_secondary_get_state(
    const nusantara_arm64_secondary_boot_t *boot);

/* Called by the assembly trampoline after switching to the private stack. */
void nusantara_arm64_secondary_bootstrap(uint64_t context_id);

/* Entry passed to PSCI CPU_ON; its first action is to establish the stack. */
void nusantara_arm64_secondary_entry(uint64_t context_id);

typedef enum nusantara_arm64_secondary_wait_status {
    NUSANTARA_ARM64_SECONDARY_WAIT_ONLINE = 0,
    NUSANTARA_ARM64_SECONDARY_WAIT_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_WAIT_FAILED,
    NUSANTARA_ARM64_SECONDARY_WAIT_TIMEOUT
} nusantara_arm64_secondary_wait_status_t;

/*
 * Bounded acquire-poll for the secondary's ONLINE publication. This only
 * confirms completion of the per-CPU bootstrap; it does not imply that the
 * CPU has initialized its GIC interface or entered a scheduler.
 */
nusantara_arm64_secondary_wait_status_t
nusantara_arm64_secondary_wait_online(
    const nusantara_arm64_secondary_boot_t *boot, uint32_t poll_limit);

typedef enum nusantara_arm64_secondary_start_status {
    NUSANTARA_ARM64_SECONDARY_START_OK = 0,
    NUSANTARA_ARM64_SECONDARY_START_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_START_NOT_PREPARED,
    NUSANTARA_ARM64_SECONDARY_START_PUBLISH_FAILED,
    NUSANTARA_ARM64_SECONDARY_START_PSCI_TRANSPORT_FAILED
} nusantara_arm64_secondary_start_status_t;

/*
 * Platform callback: clean/publish the descriptor to the point of coherency
 * and issue required barriers before firmware can release the secondary PE.
 * Return nonzero only when publication is complete.
 */
typedef int (*nusantara_arm64_secondary_publish_fn)(
    void *context, const nusantara_arm64_secondary_boot_t *boot);

/*
 * descriptor_phys and entry_phys are platform-supplied physical addresses.
 * The platform must ensure the descriptor is addressable at the same address
 * used by the secondary trampoline, and that entry_phys is executable.
 * This API deliberately does not guess virtual-to-physical translations.
 */
typedef enum nusantara_arm64_secondary_start_wait_status {
    NUSANTARA_ARM64_SECONDARY_START_WAIT_ONLINE = 0,
    NUSANTARA_ARM64_SECONDARY_START_WAIT_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SECONDARY_START_WAIT_NOT_PREPARED,
    NUSANTARA_ARM64_SECONDARY_START_WAIT_PUBLISH_FAILED,
    NUSANTARA_ARM64_SECONDARY_START_WAIT_TRANSPORT_FAILED,
    NUSANTARA_ARM64_SECONDARY_START_WAIT_FIRMWARE_REJECTED,
    NUSANTARA_ARM64_SECONDARY_START_WAIT_BOOTSTRAP_FAILED,
    NUSANTARA_ARM64_SECONDARY_START_WAIT_TIMEOUT
} nusantara_arm64_secondary_start_wait_status_t;

/*
 * Publish descriptor, request PSCI CPU_ON, then wait for the secondary's
 * acquire-published ONLINE state. Firmware nonzero return codes are rejected
 * and preserved in psci_result; a bounded wait never implies GIC/scheduler
 * readiness.
 */
nusantara_arm64_secondary_start_wait_status_t
nusantara_arm64_secondary_start_and_wait_with_transport(
    nusantara_arm64_secondary_boot_t *boot,
    uintptr_t descriptor_phys, uintptr_t entry_phys,
    nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    nusantara_arm64_secondary_publish_fn publish, void *publish_context,
    int64_t *psci_result, uint32_t poll_limit);

nusantara_arm64_secondary_start_status_t
nusantara_arm64_secondary_start_with_transport(
    nusantara_arm64_secondary_boot_t *boot,
    uintptr_t descriptor_phys, uintptr_t entry_phys,
    nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    nusantara_arm64_secondary_publish_fn publish, void *publish_context,
    int64_t *psci_result);

nusantara_arm64_secondary_start_status_t
nusantara_arm64_secondary_start(
    nusantara_arm64_secondary_boot_t *boot,
    uintptr_t descriptor_phys, uintptr_t entry_phys,
    nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_secondary_publish_fn publish, void *publish_context,
    int64_t *psci_result);

#endif
