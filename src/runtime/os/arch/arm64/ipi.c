/* SPDX-License-Identifier: Apache-2.0 */
#include "ipi.h"
#include <stddef.h>

_Static_assert(_Alignof(nusantara_arm64_ipi_mailbox_t) >= 64u,
               "IPI mailbox must be cache-line aligned");
_Static_assert(sizeof(nusantara_arm64_ipi_mailbox_t) == 64u,
               "IPI mailbox must occupy exactly one cache line");

static int mailbox_valid(const nusantara_arm64_ipi_mailbox_t *mailbox)
{
    return mailbox != 0 && (((uintptr_t)mailbox & 63u) == 0u) &&
        mailbox->magic == NUSANTARA_ARM64_IPI_MAILBOX_MAGIC &&
        __atomic_load_n(&mailbox->ready, __ATOMIC_ACQUIRE) == 1u &&
        (mailbox->target_mpidr & ~NUSANTARA_GICV3_AFFINITY_ROUTE_MASK) == 0u;
}

nusantara_arm64_ipi_status_t nusantara_arm64_ipi_mailbox_init(
    nusantara_arm64_ipi_mailbox_t *mailbox, uint32_t logical_id,
    uint64_t target_mpidr)
{
    if (mailbox == 0 || (((uintptr_t)mailbox & 63u) != 0u) ||
        (target_mpidr & ~NUSANTARA_GICV3_AFFINITY_ROUTE_MASK) != 0u)
        return NUSANTARA_ARM64_IPI_INVALID_ARGUMENT;

    mailbox->magic = NUSANTARA_ARM64_IPI_MAILBOX_MAGIC;
    mailbox->logical_id = logical_id;
    mailbox->target_mpidr = target_mpidr;
    __atomic_store_n(&mailbox->pending, 0u, __ATOMIC_RELAXED);
    for (size_t i = 0u; i < sizeof(mailbox->reserved); ++i)
        mailbox->reserved[i] = 0u;
    __atomic_store_n(&mailbox->ready, 1u, __ATOMIC_RELEASE);
    return NUSANTARA_ARM64_IPI_OK;
}

nusantara_arm64_ipi_status_t nusantara_arm64_ipi_send(
    nusantara_arm64_ipi_mailbox_t *target, uint32_t message,
    uint32_t sgi_intid, const nusantara_gicv3_sgi_transport_t *transport,
    nusantara_arm64_ipi_publish_fn publish, void *publish_context)
{
    if (!mailbox_valid(target))
        return NUSANTARA_ARM64_IPI_NOT_INITIALIZED;
    if (message >= NUSANTARA_ARM64_IPI_MAX_MESSAGE_BITS)
        return NUSANTARA_ARM64_IPI_INVALID_MESSAGE;
    if (transport == 0 || publish == 0)
        return NUSANTARA_ARM64_IPI_INVALID_ARGUMENT;

    const uint64_t bit = UINT64_C(1) << message;
    __atomic_fetch_or(&target->pending, bit, __ATOMIC_RELEASE);

    if (publish(publish_context, target) == 0)
        return NUSANTARA_ARM64_IPI_PUBLISH_FAILED;

    const nusantara_gicv3_status_t status = nusantara_gicv3_send_sgi(
        transport, target->target_mpidr, sgi_intid);
    if (status != NUSANTARA_GICV3_OK)
        return NUSANTARA_ARM64_IPI_TRANSPORT_FAILED;
    return NUSANTARA_ARM64_IPI_OK;
}

uint64_t nusantara_arm64_ipi_take_pending(
    nusantara_arm64_ipi_mailbox_t *local_mailbox)
{
    if (!mailbox_valid(local_mailbox))
        return 0u;
    return __atomic_exchange_n(&local_mailbox->pending, 0u, __ATOMIC_ACQUIRE);
}

int nusantara_arm64_ipi_handle_sgi(void *context, uint32_t intid)
{
    nusantara_arm64_ipi_dispatch_t *dispatch =
        (nusantara_arm64_ipi_dispatch_t *)context;
    uint64_t pending;
    uint64_t retry = 0u;
    uint32_t bit;
    int handled = 0;

    if (dispatch == 0 || dispatch->mailbox == 0 ||
        dispatch->handle_message == 0 || intid != dispatch->sgi_intid ||
        intid > NUSANTARA_GICV3_IRQ_SGI_LAST ||
        !mailbox_valid(dispatch->mailbox))
        return 0;

    pending = nusantara_arm64_ipi_take_pending(dispatch->mailbox);
    for (bit = 0u; bit < NUSANTARA_ARM64_IPI_MAX_MESSAGE_BITS; ++bit) {
        const uint64_t mask = UINT64_C(1) << bit;
        if ((pending & mask) == 0u)
            continue;
        if (bit > NUSANTARA_ARM64_IPI_CPU_STOP ||
            dispatch->handle_message(dispatch->message_context, bit) == 0) {
            retry |= mask;
        } else {
            handled = 1;
        }
    }
    if (retry != 0u)
        __atomic_fetch_or(&dispatch->mailbox->pending, retry, __ATOMIC_RELEASE);
    return handled;
}
