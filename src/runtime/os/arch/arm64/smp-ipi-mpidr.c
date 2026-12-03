/* SPDX-License-Identifier: Apache-2.0 */
#include "smp-ipi-mpidr.h"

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
    void *mpidr_context)
{
    uint64_t mpidr = 0u;
    uint64_t actual_affinity;
    uint64_t mailbox_affinity;

    if (runtime == 0 || local_gic == 0 || local_mailbox == 0 ||
        handler_context == 0 || handler == 0 || read_mpidr == 0 ||
        sgi_intid > NUSANTARA_GICV3_IRQ_SGI_LAST)
        return NUSANTARA_ARM64_SMP_IPI_MPIDR_INVALID_ARGUMENT;

    if (read_mpidr(mpidr_context, &mpidr) == 0)
        return NUSANTARA_ARM64_SMP_IPI_MPIDR_READ_FAILED;

    actual_affinity = mpidr & NUSANTARA_ARM64_MPIDR_AFFINITY_MASK;
    mailbox_affinity = local_mailbox->target_mpidr &
        NUSANTARA_ARM64_MPIDR_AFFINITY_MASK;
    if (actual_affinity != mailbox_affinity)
        return NUSANTARA_ARM64_SMP_IPI_MPIDR_MISMATCH;

    if (nusantara_arm64_smp_ipi_local_enable(
            runtime, local_gic, local_mailbox, expected_logical_id,
            sgi_intid, handler_context, handler) !=
        NUSANTARA_ARM64_SMP_IPI_LOCAL_OK)
        return NUSANTARA_ARM64_SMP_IPI_MPIDR_LOCAL_ENABLE_FAILED;

    return NUSANTARA_ARM64_SMP_IPI_MPIDR_OK;
}
