/* SPDX-License-Identifier: Apache-2.0 */
#include "remote-wakeup.h"
#include <stddef.h>

_Static_assert((NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY &
    (NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY - 1u)) == 0u,
    "remote wakeup capacity must be a power of two");

static int queue_valid(const nusantara_arm64_remote_wakeup_queue_t *queue)
{
    return queue != 0 &&
        (((uintptr_t)queue & 63u) == 0u) &&
        __atomic_load_n(&queue->magic, __ATOMIC_ACQUIRE) ==
            NUSANTARA_ARM64_REMOTE_WAKEUP_MAGIC;
}

nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_bind_ipi_dispatch(
    nusantara_arm64_ipi_dispatch_t *ipi_dispatch,
    nusantara_arm64_ipi_mailbox_t *mailbox,
    uint32_t sgi_intid,
    nusantara_arm64_remote_wakeup_dispatch_t *wake_dispatch)
{
    nusantara_arm64_percpu_t *current_cpu;

    if (ipi_dispatch == 0 || mailbox == 0 || wake_dispatch == 0 ||
        wake_dispatch->queue == 0 || wake_dispatch->callback_context == 0 ||
        wake_dispatch->wake_task == 0 ||
        sgi_intid > NUSANTARA_GICV3_IRQ_SGI_LAST)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT;

    if (!queue_valid(wake_dispatch->queue) ||
        mailbox->magic != NUSANTARA_ARM64_IPI_MAILBOX_MAGIC ||
        __atomic_load_n(&mailbox->ready, __ATOMIC_ACQUIRE) != 1u ||
        mailbox->logical_id != wake_dispatch->owner_logical_id)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_NOT_INITIALIZED;

    current_cpu = nusantara_arm64_percpu_current();
    if (current_cpu == 0 ||
        current_cpu->logical_id != wake_dispatch->owner_logical_id)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_WRONG_CPU;

    /* Publish a complete, validated chain only after every precondition passes. */
    ipi_dispatch->mailbox = mailbox;
    ipi_dispatch->sgi_intid = sgi_intid;
    ipi_dispatch->message_context = wake_dispatch;
    ipi_dispatch->handle_message = nusantara_arm64_remote_wakeup_handle_ipi;
    return NUSANTARA_ARM64_REMOTE_WAKEUP_OK;
}

nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_init(nusantara_arm64_remote_wakeup_queue_t *queue)
{
    uint64_t i;
    uint64_t expected = 0u;
    if (queue == 0 || (((uintptr_t)queue & 63u) != 0u))
        return NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT;

    /*
     * Claim zero-initialized storage before touching any queue field. The
     * INITIALIZING marker prevents producers from observing a partially
     * prepared queue and prevents a second init from resetting a live queue.
     */
    if (!__atomic_compare_exchange_n(&queue->magic, &expected, UINT64_MAX,
            0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_STATE;

    __atomic_store_n(&queue->enqueue_position, 0u, __ATOMIC_RELAXED);
    __atomic_store_n(&queue->dequeue_position, 0u, __ATOMIC_RELAXED);
    for (i = 0u; i < NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY; ++i) {
        queue->slots[i].task_id = 0u;
        __atomic_store_n(&queue->slots[i].sequence, i, __ATOMIC_RELAXED);
    }
    __atomic_store_n(&queue->magic,
        NUSANTARA_ARM64_REMOTE_WAKEUP_MAGIC, __ATOMIC_RELEASE);
    return NUSANTARA_ARM64_REMOTE_WAKEUP_OK;
}

nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_enqueue(
    nusantara_arm64_remote_wakeup_queue_t *queue, uint64_t task_id)
{
    uint64_t position;
    nusantara_arm64_remote_wakeup_slot_t *slot;
    if (task_id == 0u)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT;
    if (!queue_valid(queue))
        return NUSANTARA_ARM64_REMOTE_WAKEUP_NOT_INITIALIZED;

    position = __atomic_load_n(&queue->enqueue_position, __ATOMIC_RELAXED);
    for (;;) {
        uint64_t sequence;
        int64_t difference;
        uint64_t expected;
        slot = &queue->slots[position &
            (NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY - 1u)];
        sequence = __atomic_load_n(&slot->sequence, __ATOMIC_ACQUIRE);
        difference = (int64_t)(sequence - position);
        if (difference == 0) {
            expected = position;
            if (__atomic_compare_exchange_n(&queue->enqueue_position,
                    &expected, position + 1u, 1,
                    __ATOMIC_RELAXED, __ATOMIC_RELAXED))
                break;
            position = expected;
        } else if (difference < 0) {
            return NUSANTARA_ARM64_REMOTE_WAKEUP_FULL;
        } else {
            position = __atomic_load_n(&queue->enqueue_position,
                                       __ATOMIC_RELAXED);
        }
    }

    slot->task_id = task_id;
    __atomic_store_n(&slot->sequence, position + 1u, __ATOMIC_RELEASE);
    return NUSANTARA_ARM64_REMOTE_WAKEUP_OK;
}

nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_peek(
    nusantara_arm64_remote_wakeup_queue_t *queue, uint64_t *task_id)
{
    uint64_t position;
    nusantara_arm64_remote_wakeup_slot_t *slot;
    uint64_t sequence;
    if (task_id == 0)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT;
    if (!queue_valid(queue))
        return NUSANTARA_ARM64_REMOTE_WAKEUP_NOT_INITIALIZED;

    position = __atomic_load_n(&queue->dequeue_position, __ATOMIC_RELAXED);
    slot = &queue->slots[position &
        (NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY - 1u)];
    sequence = __atomic_load_n(&slot->sequence, __ATOMIC_ACQUIRE);
    if ((int64_t)(sequence - (position + 1u)) != 0)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY;

    *task_id = slot->task_id;
    return NUSANTARA_ARM64_REMOTE_WAKEUP_OK;
}

nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_dequeue(
    nusantara_arm64_remote_wakeup_queue_t *queue, uint64_t *task_id)
{
    uint64_t position;
    nusantara_arm64_remote_wakeup_slot_t *slot;
    nusantara_arm64_remote_wakeup_status_t status;
    if (task_id == 0)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT;
    status = nusantara_arm64_remote_wakeup_peek(queue, task_id);
    if (status != NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
        return status;

    position = __atomic_load_n(&queue->dequeue_position, __ATOMIC_RELAXED);
    slot = &queue->slots[position &
        (NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY - 1u)];
    __atomic_store_n(&queue->dequeue_position, position + 1u,
                     __ATOMIC_RELAXED);
    __atomic_store_n(&slot->sequence,
        position + NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY,
        __ATOMIC_RELEASE);
    return NUSANTARA_ARM64_REMOTE_WAKEUP_OK;
}

nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_notify(
    nusantara_arm64_ipi_mailbox_t *target_mailbox,
    uint32_t sgi_intid,
    const nusantara_gicv3_sgi_transport_t *transport,
    nusantara_arm64_ipi_publish_fn publish,
    void *publish_context)
{
    const nusantara_arm64_ipi_status_t status = nusantara_arm64_ipi_send(
        target_mailbox, NUSANTARA_ARM64_IPI_RESCHEDULE, sgi_intid,
        transport, publish, publish_context);
    if (status == NUSANTARA_ARM64_IPI_OK)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_OK;
    if (status == NUSANTARA_ARM64_IPI_INVALID_ARGUMENT ||
        status == NUSANTARA_ARM64_IPI_INVALID_MESSAGE)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT;
    if (status == NUSANTARA_ARM64_IPI_NOT_INITIALIZED)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_NOT_INITIALIZED;
    return NUSANTARA_ARM64_REMOTE_WAKEUP_NOTIFY_FAILED;
}

int nusantara_arm64_remote_wakeup_handle_ipi(void *context, uint32_t message)
{
    nusantara_arm64_remote_wakeup_dispatch_t *dispatch =
        (nusantara_arm64_remote_wakeup_dispatch_t *)context;
    uint64_t task_id;
    uint32_t processed = 0u;
    nusantara_arm64_percpu_t *current_cpu;
    nusantara_arm64_remote_wakeup_status_t queue_status;

    if (message != NUSANTARA_ARM64_IPI_RESCHEDULE || dispatch == 0 ||
        dispatch->wake_task == 0 || !queue_valid(dispatch->queue))
        return 0;

    /* A misrouted SGI must not consume a queue owned by another CPU. */
    current_cpu = nusantara_arm64_percpu_current();
    if (current_cpu == 0 ||
        current_cpu->logical_id != dispatch->owner_logical_id)
        return 0;

    while (processed < NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY) {
        /*
         * Empty is a successfully handled no-op: acknowledge the RESCHEDULE
         * bit instead of leaving it pending forever. Other failures retry.
         */
        queue_status = nusantara_arm64_remote_wakeup_peek(
            dispatch->queue, &task_id);
        if (queue_status == NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY)
            return 1;
        if (queue_status != NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
            return 0;

        /*
         * Peek first: a rejected wakeup stays at the queue head. Only the
         * owner-CPU consumer advances the dequeue position after acceptance.
         */
        {
            const nusantara_arm64_remote_wakeup_result_t result =
                dispatch->wake_task(dispatch->callback_context, task_id);
            if (result == NUSANTARA_ARM64_REMOTE_WAKEUP_RETRY)
                return 0;
            if (result != NUSANTARA_ARM64_REMOTE_WAKEUP_ACCEPT &&
                result != NUSANTARA_ARM64_REMOTE_WAKEUP_DISCARD)
                return 0; /* Unknown callback result: fail closed and retain head. */
        }
        if (nusantara_arm64_remote_wakeup_dequeue(dispatch->queue, &task_id) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
            return 0;
        ++processed;
    }

    /* Keep the IPI pending if producers filled the queue while we drained it. */
    queue_status = nusantara_arm64_remote_wakeup_peek(dispatch->queue, &task_id);
    return queue_status == NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY;
}
