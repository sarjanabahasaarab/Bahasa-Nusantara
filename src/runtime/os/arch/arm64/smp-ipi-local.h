/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SMP_IPI_LOCAL_H
#define NUSANTARA_ARM64_SMP_IPI_LOCAL_H

#include "gicv3.h"
#include "ipi.h"
#include "irq-runtime.h"
#include <stdint.h>

typedef enum nusantara_arm64_smp_ipi_local_status {
    NUSANTARA_ARM64_SMP_IPI_LOCAL_OK = 0,
    NUSANTARA_ARM64_SMP_IPI_LOCAL_INVALID_ARGUMENT,
    NUSANTARA_ARM64_SMP_IPI_LOCAL_WRONG_CPU,
    NUSANTARA_ARM64_SMP_IPI_LOCAL_NOT_READY,
    NUSANTARA_ARM64_SMP_IPI_LOCAL_HANDLER_BIND_FAILED,
    NUSANTARA_ARM64_SMP_IPI_LOCAL_SGI_ENABLE_FAILED
} nusantara_arm64_smp_ipi_local_status_t;

/*
 * Must run on the PE whose local GIC Redistributor and per-CPU runtime are
 * supplied. Binds the IRQ runtime handler before enabling the selected SGI.
 * The caller must ensure mailbox target_mpidr was created for this PE.
 */
nusantara_arm64_smp_ipi_local_status_t
nusantara_arm64_smp_ipi_local_enable(
    nusantara_arm64_irq_runtime_t *runtime,
    nusantara_gicv3_t *local_gic,
    const nusantara_arm64_ipi_mailbox_t *local_mailbox,
    uint32_t expected_logical_id,
    uint32_t sgi_intid,
    void *handler_context,
    nusantara_arm64_irq_ipi_fn handler);

#endif
