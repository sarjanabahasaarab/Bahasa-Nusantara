/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_REMOTE_WAKEUP_H
#define NUSANTARA_ARM64_REMOTE_WAKEUP_H

#include "ipi.h"
#include "percpu.h"
#include <stdint.h>

#define NUSANTARA_ARM64_REMOTE_WAKEUP_MAGIC UINT64_C(0x4e55534152574b50)
#define NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY 32u

typedef enum nusantara_arm64_remote_wakeup_status {
    NUSANTARA_ARM64_REMOTE_WAKEUP_OK = 0,
    NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT,
    NUSANTARA_ARM64_REMOTE_WAKEUP_NOT_INITIALIZED,
    NUSANTARA_ARM64_REMOTE_WAKEUP_FULL,
    NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY,
    NUSANTARA_ARM64_REMOTE_WAKEUP_NOTIFY_FAILED,
    NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_STATE,
    NUSANTARA_ARM64_REMOTE_WAKEUP_WRONG_CPU
} nusantara_arm64_remote_wakeup_status_t;

/*
 * Bounded MPSC queue: any CPUs may enqueue; only the owning target CPU drains.
 * Queue storage must be zero-initialized before its one-shot init call, cache-
 * coherent, and remain alive while producers exist. Reinitialization is rejected.
 */
typedef struct nusantara_arm64_remote_wakeup_slot {
    uint64_t sequence;
    uint64_t task_id;
} nusantara_arm64_remote_wakeup_slot_t;

typedef struct nusantara_arm64_remote_wakeup_queue {
    _Alignas(64) uint64_t magic;
    uint64_t enqueue_position;
    uint64_t dequeue_position;
    nusantara_arm64_remote_wakeup_slot_t slots[NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY];
} nusantara_arm64_remote_wakeup_queue_t;

/*
 * ACCEPT: task is now READY/otherwise safely acknowledged by its owner.
 * RETRY: transient condition; keep the head request queued.
 * DISCARD: definitively stale/terminal ID; drop it so it cannot block the FIFO.
 */
typedef enum nusantara_arm64_remote_wakeup_result {
    NUSANTARA_ARM64_REMOTE_WAKEUP_DISCARD = -1,
    NUSANTARA_ARM64_REMOTE_WAKEUP_RETRY = 0,
    NUSANTARA_ARM64_REMOTE_WAKEUP_ACCEPT = 1
} nusantara_arm64_remote_wakeup_result_t;

typedef nusantara_arm64_remote_wakeup_result_t (*nusantara_arm64_remote_wakeup_fn)(
    void *context, uint64_t task_id);

typedef struct nusantara_arm64_remote_wakeup_dispatch {
    nusantara_arm64_remote_wakeup_queue_t *queue;
    void *callback_context;
    nusantara_arm64_remote_wakeup_fn wake_task;
    uint32_t owner_logical_id;
} nusantara_arm64_remote_wakeup_dispatch_t;

/*
 * Bind the two-stage SGI dispatch chain:
 * IRQ runtime -> nusantara_arm64_ipi_handle_sgi() -> remote wakeup handler.
 * Must be called on the queue/mailbox owner CPU before enabling the SGI.
 */
nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_bind_ipi_dispatch(
    nusantara_arm64_ipi_dispatch_t *ipi_dispatch,
    nusantara_arm64_ipi_mailbox_t *mailbox,
    uint32_t sgi_intid,
    nusantara_arm64_remote_wakeup_dispatch_t *wake_dispatch);

nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_init(nusantara_arm64_remote_wakeup_queue_t *queue);

/* Multi-producer enqueue. Task IDs must be nonzero and unique within their scheduler. */
nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_enqueue(
    nusantara_arm64_remote_wakeup_queue_t *queue, uint64_t task_id);

/* Inspect the head without releasing it; only the single consumer may call this. */
nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_peek(
    nusantara_arm64_remote_wakeup_queue_t *queue, uint64_t *task_id);

/* Single-consumer dequeue; call only on the CPU that owns this queue. */
nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_dequeue(
    nusantara_arm64_remote_wakeup_queue_t *queue, uint64_t *task_id);

/*
 * Send the RESCHEDULE SGI after one or more requests have been enqueued.
 * If notification fails, requests remain queued; retry this function without
 * enqueuing the same task again.
 */
nusantara_arm64_remote_wakeup_status_t
nusantara_arm64_remote_wakeup_notify(
    nusantara_arm64_ipi_mailbox_t *target_mailbox,
    uint32_t sgi_intid,
    const nusantara_gicv3_sgi_transport_t *transport,
    nusantara_arm64_ipi_publish_fn publish,
    void *publish_context);

/*
 * Install as ipi_dispatch.handle_message. The handler verifies the active
 * per-CPU logical ID against owner_logical_id before consuming any request.
 * RETRY leaves the head queued;
 * ACCEPT and DISCARD both consume it. DISCARD is valid only when the owner
 * CPU has proven the ID stale/terminal and task IDs cannot be reused.
 */
int nusantara_arm64_remote_wakeup_handle_ipi(
    void *context, uint32_t message);

#endif
