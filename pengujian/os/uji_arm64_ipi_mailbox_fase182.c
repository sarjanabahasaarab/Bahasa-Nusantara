/* SPDX-License-Identifier: Apache-2.0 */
#include "ipi.h"
#include <stdint.h>
#include <stdio.h>

typedef struct ipi_probe {
    unsigned publish_calls;
    unsigned sgi_calls;
    int publish_ok;
    uint64_t sgi_value;
} ipi_probe_t;

static int publish_mailbox(void *context,
    const nusantara_arm64_ipi_mailbox_t *mailbox)
{
    ipi_probe_t *probe = context;
    ++probe->publish_calls;
    return probe->publish_ok && mailbox->ready == 1u;
}

static void write_sgi(void *context, uint64_t value)
{
    ipi_probe_t *probe = context;
    ++probe->sgi_calls;
    probe->sgi_value = value;
}

static void isb(void *context) { (void)context; }

static int fail(const char *message)
{
    fprintf(stderr, "Phase 182 IPI mailbox: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    _Alignas(64) static nusantara_arm64_ipi_mailbox_t mailbox;
    ipi_probe_t probe = {0};
    const nusantara_gicv3_sgi_transport_t transport = {
        &probe, write_sgi, isb
    };
    probe.publish_ok = 1;

    if (nusantara_arm64_ipi_mailbox_init(&mailbox, 2u,
            UINT64_C(0x0000000100020304)) != NUSANTARA_ARM64_IPI_OK)
        return fail("mailbox init rejected valid CPU affinity");

    if (nusantara_arm64_ipi_send(&mailbox, NUSANTARA_ARM64_IPI_RESCHEDULE,
            1u, &transport, publish_mailbox, &probe) != NUSANTARA_ARM64_IPI_OK)
        return fail("reschedule IPI send failed");
    if (nusantara_arm64_ipi_send(&mailbox, NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN,
            1u, &transport, publish_mailbox, &probe) != NUSANTARA_ARM64_IPI_OK)
        return fail("TLB shootdown IPI send failed");
    if (probe.publish_calls != 2u || probe.sgi_calls != 2u)
        return fail("publish must precede each SGI send");
    if (nusantara_arm64_ipi_take_pending(&mailbox) !=
        ((UINT64_C(1) << NUSANTARA_ARM64_IPI_RESCHEDULE) |
         (UINT64_C(1) << NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN)))
        return fail("pending messages were not atomically collected");
    if (nusantara_arm64_ipi_take_pending(&mailbox) != 0u)
        return fail("take_pending did not clear consumed bits");

    probe.publish_ok = 0;
    if (nusantara_arm64_ipi_send(&mailbox, NUSANTARA_ARM64_IPI_CALL_FUNCTION,
            1u, &transport, publish_mailbox, &probe) !=
            NUSANTARA_ARM64_IPI_PUBLISH_FAILED)
        return fail("publication failure not reported");
    if (nusantara_arm64_ipi_take_pending(&mailbox) !=
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_CALL_FUNCTION))
        return fail("pending message lost after publication failure");

    probe.publish_ok = 1;
    if (nusantara_arm64_ipi_send(&mailbox, 64u, 1u, &transport,
            publish_mailbox, &probe) != NUSANTARA_ARM64_IPI_INVALID_MESSAGE)
        return fail("out-of-range message bit accepted");
    if (nusantara_arm64_ipi_send(&mailbox, NUSANTARA_ARM64_IPI_CPU_STOP,
            16u, &transport, publish_mailbox, &probe) !=
            NUSANTARA_ARM64_IPI_TRANSPORT_FAILED)
        return fail("invalid SGI ID transport error not propagated");
    if (nusantara_arm64_ipi_take_pending(&mailbox) !=
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_CPU_STOP))
        return fail("pending message lost after SGI failure");

    if (nusantara_arm64_ipi_send(&mailbox, 0u, 1u, &transport, 0, &probe) !=
        NUSANTARA_ARM64_IPI_INVALID_ARGUMENT)
        return fail("missing publication callback accepted");

    puts("Phase 182 IPI mailbox: PASS");
    return 0;
}
