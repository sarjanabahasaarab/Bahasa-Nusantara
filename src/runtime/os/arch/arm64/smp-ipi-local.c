/* SPDX-License-Identifier: Apache-2.0 */
#include "smp-ipi-local.h"
#include "percpu.h"
#include <stddef.h>

nusantara_arm64_smp_ipi_local_status_t
nusantara_arm64_smp_ipi_local_enable(
    nusantara_arm64_irq_runtime_t *runtime,
    nusantara_gicv3_t *local_gic,
    const nusantara_arm64_ipi_mailbox_t *local_mailbox,
    uint32_t expected_logical_id,
    uint32_t sgi_intid,
    void *handler_context,
    nusantara_arm64_irq_ipi_fn handler)
{
    nusantara_arm64_percpu_t *current;

    if (runtime == 0 || local_gic == 0 || local_mailbox == 0 ||
        handler_context == 0 || handler == 0 ||
        sgi_intid > NUSANTARA_GICV3_IRQ_SGI_LAST)
        return NUSANTARA_ARM64_SMP_IPI_LOCAL_INVALID_ARGUMENT;

    current = nusantara_arm64_percpu_current();
    if (current == 0 || current->logical_id != expected_logical_id ||
        local_mailbox->logical_id != expected_logical_id)
        return NUSANTARA_ARM64_SMP_IPI_LOCAL_WRONG_CPU;

    if (runtime->initialized == 0u ||
        local_gic->distributor_ready == 0u ||
        local_gic->redistributor_ready == 0u ||
        local_gic->cpu_interface_ready == 0u ||
        local_gic->redistributor_base == 0u ||
        (((uintptr_t)local_mailbox & 63u) != 0u) ||
        local_mailbox->magic != NUSANTARA_ARM64_IPI_MAILBOX_MAGIC ||
        __atomic_load_n(&local_mailbox->ready, __ATOMIC_ACQUIRE) != 1u)
        return NUSANTARA_ARM64_SMP_IPI_LOCAL_NOT_READY;

    /* Handler must be visible before the local Redistributor enables the SGI. */
    if (nusantara_arm64_irq_runtime_bind_ipi(
            runtime, handler_context, handler) !=
        NUSANTARA_ARM64_IRQ_RUNTIME_OK)
        return NUSANTARA_ARM64_SMP_IPI_LOCAL_HANDLER_BIND_FAILED;

    if (nusantara_gicv3_enable_sgi(local_gic, sgi_intid) !=
        NUSANTARA_GICV3_OK)
        return NUSANTARA_ARM64_SMP_IPI_LOCAL_SGI_ENABLE_FAILED;

    return NUSANTARA_ARM64_SMP_IPI_LOCAL_OK;
}
