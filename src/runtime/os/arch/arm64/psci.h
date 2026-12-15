/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_PSCI_H
#define NUSANTARA_ARM64_PSCI_H

#include <stdint.h>

#define NUSANTARA_ARM64_PSCI_VERSION_0_2 0x00000002u
#define NUSANTARA_ARM64_PSCI_FN_CPU_ON64 UINT32_C(0xc4000003)

typedef enum nusantara_arm64_psci_conduit {
    NUSANTARA_ARM64_PSCI_CONDUIT_HVC = 1,
    NUSANTARA_ARM64_PSCI_CONDUIT_SMC = 2
} nusantara_arm64_psci_conduit_t;

typedef enum nusantara_arm64_psci_status {
    NUSANTARA_ARM64_PSCI_OK = 0,
    NUSANTARA_ARM64_PSCI_INVALID_ARGUMENT,
    NUSANTARA_ARM64_PSCI_UNSUPPORTED_HOST
} nusantara_arm64_psci_status_t;

/* Transport seam makes PSCI argument contracts testable without starting CPUs. */
typedef int64_t (*nusantara_arm64_psci_transport_fn)(
    void *context, nusantara_arm64_psci_conduit_t conduit,
    uint32_t function_id, uint64_t arg0, uint64_t arg1, uint64_t arg2);

/*
 * Request PSCI CPU_ON using the PSCI 0.2+ 64-bit function ID.
 * The raw firmware return value is written to psci_result (0 means success;
 * negative values are PSCI-defined errors). This function does not claim that
 * the secondary CPU has reached its online/ready state.
 */
nusantara_arm64_psci_status_t nusantara_arm64_psci_cpu_on_with_transport(
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    nusantara_arm64_psci_conduit_t conduit, uint64_t target_mpidr,
    uintptr_t secondary_entry, uint64_t context_id, int64_t *psci_result);

/* Native EL1 call. On non-AArch64 hosts this returns UNSUPPORTED_HOST. */
nusantara_arm64_psci_status_t nusantara_arm64_psci_cpu_on(
    nusantara_arm64_psci_conduit_t conduit, uint64_t target_mpidr,
    uintptr_t secondary_entry, uint64_t context_id, int64_t *psci_result);

#endif
