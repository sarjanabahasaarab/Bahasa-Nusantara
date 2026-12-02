/* SPDX-License-Identifier: Apache-2.0 */
#include "remote-wakeup.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct probe {
    unsigned publish_calls;
    unsigned sgi_calls;
    int publish_ok;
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
static void record_wakeup(void *context, uint64_t task_id)
{
    probe_t *p = context;
    if (p->received_count < NUSANTARA_ARM64_REMOTE_WAKEUP_CAPACITY)
        p->received[p->received_count++] = task_id;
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
    probe_t probe = {0};
    nusantara_arm64_remote_wakeup_dispatch_t dispatch = {
        &queue, &probe, record_wakeup
    };
    const nusantara_gicv3_sgi_transport_t transport = {
        &probe, write_sgi, isb
    };
    uint64_t id;
    unsigned i;
    probe.publish_ok = 1;

    if (nusantara_arm64_remote_wakeup_init(&queue) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_OK)
        return fail("queue init");
    if (nusantara_arm64_ipi_mailbox_init(&mailbox, 1u, 0u) !=
        NUSANTARA_ARM64_IPI_OK)
        return fail("target mailbox init");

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
        NUSANTARA_ARM64_REMOTE_WAKEUP_OK ||
        nusantara_arm64_remote_wakeup_handle_ipi(&dispatch,
            NUSANTARA_ARM64_IPI_RESCHEDULE) != 1)
        return fail("RESCHEDULE handler did not drain queue");
    if (probe.received_count != 1u || probe.received[0] != 77u)
        return fail("target callback did not receive task ID");
    if (nusantara_arm64_remote_wakeup_handle_ipi(&dispatch,
            NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN) != 0)
        return fail("non-reschedule IPI accepted");
    if (nusantara_arm64_remote_wakeup_dequeue(&queue, &id) !=
        NUSANTARA_ARM64_REMOTE_WAKEUP_EMPTY)
        return fail("handler left queued request");

    puts("Phase 188 remote wakeup: PASS");
    return 0;
}
