/* SPDX-License-Identifier: Apache-2.0 */
#include "remote-wakeup.h"
#include "percpu.h"
#include <stdint.h>
#include <stdio.h>
#include <pthread.h>

typedef struct probe {
    unsigned publish_calls;
    unsigned sgi_calls;
    int publish_ok;
    int callback_accept;
    uint64_t sgi_value;
    uint64_t received[NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY];
    unsigned received_count;
} probe_t;

static int publish_mailbox(void *context,
    const nusantara_arm64_ipi_mailbox_t *mailbox)
{
    probe_t *p = context;
    ++p->publish_calls;
    return p->publish_ok && mailbox->ready == 1u;
}
static void write_sgi(void *context, uint64_t value)
{
    probe_t *p = context;
    ++p->sgi_calls;
    p->sgi_value = value;
}
static void isb(void *context) { (void)context; }
static nusantara_arm64_remote_wakeup_result_t record_wakeup(
    void *context, uint64_t task_id)
{
    probe_t *p = context;
    if (task_id == 66u)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_DISCARD;
    if (!p->callback_accept)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_RETRY;
    if (p->received_count < NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY)
        p->received[p->received_count++] = task_id;
    return NUSANTARA_ARM64_REMOTE_WAKEUP_ACCEPT;
}
typedef struct producer_args {
    nusantara_arm64_remote_wakeup_queue_t *queue;
    uint64_t first_id;
    unsigned count;
    unsigned *done;
} producer_args_t;

static void *producer_thread(void *argument)
{
    producer_args_t *args = argument;
    unsigned i;
    for (i = 0u; i < args->count; ++i) {
        const uint64_t id = args->first_id + i;
        while (nusantara_arm64_remote_wakeup_enqueue(args->queue, id) ==
               NUSANTARA_ARM64_REMOTE_WAKEUP_FULL) {
            /* Retry while the target CPU frees a slot. */
        }
    }
    __atomic_add_fetch(args->done, 1u, __ATOMIC_RELEASE);
    return 0;
}

static int fail(const char *message)
{
    fprintf(stderr, "Phase 188 remote wakeup: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    _Alignas(64) static nusantara_arm64_remote_wakeup_queue_t queue;
    _Alignas(64) static nusantara_arm64_ipi_mailbox_t mailbox;
    _Alignas(64) static nusantara_arm64_percpu_t owner_cpu;
    _Alignas(64) static nusantara_arm64_percpu_t wrong_cpu;
    static int cpu_context;
    probe_t probe = {0};
    nusantara_arm64_remote_wakeup_dispatch_t dispatch = {
        &queue, &probe, record_wakeup, 1u
    };
    nusantara_arm64_ipi_dispatch_t ipi_dispatch = {0};
    const nusantara_gicv3_sgi_transport_t transport = {
        &probe, write_sgi, isb
    };
    uint64_t id;
    unsigned i;
    unsigned producers_done = 0u;
    unsigned char seen[4001] = {0};
    pthread_t threads[4];
    producer_args_t args[4];
    probe.publish_ok = 1;

    if (nusantara_arm64_percpu_prepare(&owner_cpu, 1u) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&owner_cpu, &cpu_context, &cpu_context,
            &cpu_context, 0x1000u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&owner_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_prepare(&wrong_cpu, 2u) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&wrong_cpu, &cpu_context, &cpu_context,
            &cpu_context, 0x2000u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&wrong_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_set_current(&owner_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("per-CPU owner setup");

    if (nusantara_arm64_remote_wakeup_init(&queue) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
        return fail("queue init");
    if (nusantara_arm64_ipi_mailbox_init(&mailbox, 1u, 0u) !=
        NUSANTARA_ARM64_IPI_OK)
        return fail("target mailbox init");
    if (nusantara_arm64_remote_wakeup_bind_ipi_dispatch(&ipi_dispatch,
            &mailbox, 1u, &dispatch) != NUSANTARA_ARM64_REMOTE_WAKEUP_OK ||
        ipi_dispatch.mailbox != &mailbox || ipi_dispatch.sgi_intid != 1u ||
        ipi_dispatch.message_context != &dispatch ||
        ipi_dispatch.handle_message != nusantara_arm64_remote_wakeup_handle_ipi)
        return fail("validated IPI dispatch chain binding");

    if (nusantara_arm64_percpu_set_current(&wrong_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("switch to wrong CPU before binding check");
    {
        nusantara_arm64_ipi_dispatch_t rejected_dispatch = {0};
        if (nusantara_arm64_remote_wakeup_bind_ipi_dispatch(
                &rejected_dispatch, &mailbox, 1u, &dispatch) !=
                NUSANTARA_ARM64_REMOTE_WAKEUP_WRONG_CPU ||
            rejected_dispatch.mailbox != 0 ||
            rejected_dispatch.handle_message != 0)
            return fail("wrong CPU modified IPI dispatch binding");
    }
    if (nusantara_arm64_percpu_set_current(&owner_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("restore owner CPU after binding check");

    for (i = 1u; i <= NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY; ++i) {
        if (nusantara_arm64_remote_wakeup_enqueue(&queue, i) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
            return fail("enqueue before capacity");
    }
    if (nusantara_arm64_remote_wakeup_enqueue(&queue, 99u) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_FULL)
        return fail("bounded queue did not report full");
    if (nusantara_arm64_remote_wakeup_enqueue(&queue, 0u) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_ARGUMENT)
        return fail("zero task ID accepted");

    probe.publish_ok = 0;
    if (nusantara_arm64_remote_wakeup_notify(&mailbox, 1u, &transport,
            publish_mailbox, &probe) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_NOTIFY_FAILED)
        return fail("notification failure not surfaced");
    if (nusantara_arm64_ipi_take_pending(&mailbox) !=
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_RESCHEDULE))
        return fail("failed notification did not preserve IPI pending bit");

    probe.publish_ok = 1;
    if (nusantara_arm64_remote_wakeup_notify(&mailbox, 1u, &transport,
            publish_mailbox, &probe) != NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
        return fail("notification retry");
    if (probe.sgi_calls != 1u)
        return fail("retry did not send exactly one SGI");

    for (i = 1u; i <= NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY; ++i) {
        if (nusantara_arm64_remote_wakeup_dequeue(&queue, &id) !=
                NUSANTARA_ARM64_REMOTE_WAKEUP_OK || id != i)
            return fail("FIFO dequeue ordering");
    }
    if (nusantara_arm64_remote_wakeup_dequeue(&queue, &id) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY)
        return fail("empty queue status");

    if (nusantara_arm64_remote_wakeup_enqueue(&queue, 77u) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
        return fail("enqueue callback retry probe");
    if (nusantara_arm64_percpu_set_current(&wrong_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("switch to non-owner CPU");
    if (nusantara_arm64_remote_wakeup_handle_ipi(&dispatch,
            NUSANTARA_ARM64_IPI_RESCHEDULE) != 0)
        return fail("non-owner CPU consumed target queue");
    if (nusantara_arm64_remote_wakeup_peek(&queue, &id) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK || id != 77u)
        return fail("non-owner CPU changed queue head");
    if (nusantara_arm64_percpu_set_current(&owner_cpu) !=
            NUSANTARA_ARM64_PERCPU_OK)
        return fail("restore owner CPU");
    probe.callback_accept = 0;
    if (nusantara_arm64_remote_wakeup_handle_ipi(&dispatch,
            NUSANTARA_ARM64_IPI_RESCHEDULE) != 0)
        return fail("rejected callback reported handled");
    if (nusantara_arm64_remote_wakeup_peek(&queue, &id) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK || id != 77u)
        return fail("rejected callback lost queued task");
    probe.callback_accept = 1;
    if (nusantara_arm64_remote_wakeup_handle_ipi(&dispatch,
            NUSANTARA_ARM64_IPI_RESCHEDULE) != 1)
        return fail("accepted callback did not drain queue");
    if (probe.received_count != 1u || probe.received[0] != 77u)
        return fail("target callback did not receive task ID");
    if (nusantara_arm64_remote_wakeup_handle_ipi(&dispatch,
            NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN) != 0)
        return fail("non-reschedule IPI accepted");
    if (nusantara_arm64_remote_wakeup_dequeue(&queue, &id) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY)
        return fail("handler left queued request");

    /* A definitively stale head must be discarded so a valid request behind it progresses. */
    if (nusantara_arm64_remote_wakeup_enqueue(&queue, 66u) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK ||
        nusantara_arm64_remote_wakeup_enqueue(&queue, 78u) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
        return fail("enqueue stale-discard probe");
    if (nusantara_arm64_remote_wakeup_handle_ipi(&dispatch,
            NUSANTARA_ARM64_IPI_RESCHEDULE) != 1)
        return fail("stale head was not consumed");
    if (probe.received_count != 2u || probe.received[1] != 78u)
        return fail("valid request behind stale head did not progress");
    if (nusantara_arm64_remote_wakeup_dequeue(&queue, &id) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY)
        return fail("stale-discard handler left queued request");

    /*
     * Exercise the complete software dispatch chain used by the IRQ runtime:
     * mailbox pending bit -> IPI SGI dispatcher -> remote-wakeup consumer.
     */
    if (nusantara_arm64_remote_wakeup_enqueue(&queue, 88u) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK ||
        nusantara_arm64_remote_wakeup_notify(&mailbox, 1u, &transport,
            publish_mailbox, &probe) != NUSANTARA_ARM64_REMOTE_WAKEUP_OK ||
        nusantara_arm64_ipi_handle_sgi(&ipi_dispatch, 1u) != 1 ||
        probe.received_count != 3u || probe.received[2] != 88u ||
        __atomic_load_n(&mailbox.ack_seq, __ATOMIC_ACQUIRE) !=
            __atomic_load_n(&mailbox.request_seq, __ATOMIC_ACQUIRE))
        return fail("mailbox-to-IPI-to-remote-wakeup dispatch chain");

    /* A coalesced/spurious RESCHEDULE with an empty queue must still be ACKed. */
    if (nusantara_arm64_remote_wakeup_notify(&mailbox, 1u, &transport,
            publish_mailbox, &probe) != NUSANTARA_ARM64_REMOTE_WAKEUP_OK ||
        nusantara_arm64_ipi_handle_sgi(&ipi_dispatch, 1u) != 1 ||
        __atomic_load_n(&mailbox.ack_seq, __ATOMIC_ACQUIRE) !=
            __atomic_load_n(&mailbox.request_seq, __ATOMIC_ACQUIRE))
        return fail("empty RESCHEDULE did not complete and acknowledge");

    /* RETRY must preserve both the queue head and the mailbox pending bit. */
    if (nusantara_arm64_remote_wakeup_enqueue(&queue, 89u) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
        return fail("enqueue IPI retry probe");
    probe.callback_accept = 0;
    if (nusantara_arm64_remote_wakeup_notify(&mailbox, 1u, &transport,
            publish_mailbox, &probe) != NUSANTARA_ARM64_REMOTE_WAKEUP_OK ||
        nusantara_arm64_ipi_handle_sgi(&ipi_dispatch, 1u) != 1 ||
        (__atomic_load_n(&mailbox.pending, __ATOMIC_ACQUIRE) &
            (UINT64_C(1) << NUSANTARA_ARM64_IPI_RESCHEDULE)) == 0u ||
        __atomic_load_n(&mailbox.ack_seq, __ATOMIC_ACQUIRE) ==
            __atomic_load_n(&mailbox.request_seq, __ATOMIC_ACQUIRE) ||
        nusantara_arm64_remote_wakeup_peek(&queue, &id) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_OK || id != 89u)
        return fail("RETRY was not acknowledged as handled while preserving pending IPI and queue head");

    probe.callback_accept = 1;
    if (nusantara_arm64_ipi_handle_sgi(&ipi_dispatch, 1u) != 1 ||
        probe.received_count != 4u || probe.received[3] != 89u ||
        __atomic_load_n(&mailbox.ack_seq, __ATOMIC_ACQUIRE) !=
            __atomic_load_n(&mailbox.request_seq, __ATOMIC_ACQUIRE))
        return fail("retried RESCHEDULE did not drain and acknowledge");

    /* A live queue must never be reset: doing so could erase pending wakeups. */
    if (nusantara_arm64_remote_wakeup_init(&queue) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_INVALID_STATE)
        return fail("live queue reinitialization was not rejected");

    /* Exercise simultaneous producers against the single target-CPU consumer. */
    for (i = 0u; i < 4u; ++i) {
        args[i].queue = &queue;
        args[i].first_id = (uint64_t)i * 1000u + 1u;
        args[i].count = 1000u;
        args[i].done = &producers_done;
        if (pthread_create(&threads[i], 0, producer_thread, &args[i]) != 0)
            return fail("producer thread creation");
    }
    for (;;) {
        const nusantara_arm64_remote_wakeup_status_t status =
            nusantara_arm64_remote_wakeup_dequeue(&queue, &id);
        if (status == NUSANTARA_ARM64_REMOTE_WAKEUP_OK) {
            if (id == 0u || id > 4000u || seen[id] != 0u)
                return fail("MPSC stress produced invalid or duplicate task ID");
            seen[id] = 1u;
        } else if (__atomic_load_n(&producers_done, __ATOMIC_ACQUIRE) == 4u) {
            break;
        }
    }
    for (i = 0u; i < 4u; ++i) {
        if (pthread_join(threads[i], 0) != 0)
            return fail("producer thread join");
    }
    for (i = 1u; i <= 4000u; ++i) {
        if (seen[i] == 0u)
            return fail("MPSC stress lost a task ID");
    }

    puts("Phase 188 remote wakeup: PASS");
    return 0;
}
