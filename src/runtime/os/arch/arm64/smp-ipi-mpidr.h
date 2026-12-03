/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SMP_IPI_MPIDR_H
#define NUSANTARA_ARM64_SMP_IPI_MPIDR_H

#include "smp-ipi-local.h"

#define NUSANTARA_ARM64_MPIDR_AFFINITY_MASK UINT64_C(0x000000ff00ffffff)

typedef int (*nusantara_arm64_read_mpidr_fn)(void *context, uint64_t *mpidr);

typedef enum nusantara_arm64_smp_ipi_mpidr_status {
    NUSANTARA_ARM64_SMP_IPI_MPIDR_OK = 0,
    NUSANTARA_ARM64_SMP_IPI_MPIDR_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SMP_IPI_MPIDR_READ_FAILED,
    NUSANTARA_ARM64_SMP_IPI_MPIDR_MISMATCH,
    NUSANTARA_ARM64_SMP_IPI_MPIDR_LOCAL_ENABLE_FAILED
} nusantara_arm64_smp_ipi_mpidr_status_t;

/*
 * Verify the executing PE's MPIDR affinity against the target mailbox before
 * binding its IPI handler and enabling the local SGI. The reader must obtain
 * MPIDR_EL1 on the current PE; host tests may provide a deterministic reader.
 */
nusantara_arm64_smp_ipi_mpidr_status_t
nusantara_arm64_smp_ipi_enable_verified_current(
    nusantara_arm64_irq_runtime_t *runtime,
    nusantara_gicv3_t *local_gic,
    const nusantara_arm64_ipi_mailbox_t *local_mailbox,
    uint32_t expected_logical_id,
    uint32_t sgi_intid,
    void *handler_context,
    nusantara_arm64_irq_ipi_fn handler,
    nusantara_arm64_read_mpidr_fn read_mpidr,
    void *mpidr_context);

#endif
