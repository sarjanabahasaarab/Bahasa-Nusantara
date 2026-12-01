/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SECONDARY_BOOT_H
#define NUSANTARA_ARM64_SECONDARY_BOOT_H

#include "percpu.h"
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

#endif
