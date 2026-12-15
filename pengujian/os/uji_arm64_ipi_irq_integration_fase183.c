/* SPDX-License-Identifier: Apache-2.0 */
#include "ipi.h"
#include "irq-runtime.h"
#include <stdint.h>
#include <stdio.h>

typedef struct probe {
    uint32_t iar;
    uint32_t eoi;
    unsigned eoi_count;
    unsigned messages[4];
    int fail_message;
} probe_t;

static uint32_t read_iar(void *context)
{
    return ((probe_t *)context)->iar;
}
static void write_eoir(void *context, uint32_t token)
{
    probe_t *p = context;
    p->eoi = token;
    ++p->eoi_count;
}
static int handle_message(void *context, uint32_t message)
{
    probe_t *p = context;
    if (message >= 4u || (int)message == p->fail_message)
        return 0;
    ++p->messages[message];
    return 1;
}
static int fail(const char *message)
{
    fprintf(stderr, "Phase 183 SGI integration: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    _Alignas(64) static nusantara_arm64_ipi_mailbox_t mailbox;
    nusantara_arm64_ipi_dispatch_t dispatch;
    nusantara_arm64_irq_runtime_t runtime = {0};
    nusantara_arm64_generic_timer_t timer = {0};
    nusantara_os_scheduler_t scheduler = {0};
    /* Zero is a valid message ID (RESCHEDULE), not the success sentinel. */
    probe_t probe = {.fail_message = -1};
    nusantara_gicv3_cpu_interface_t cpu = {0};

    cpu.context = &probe;
    cpu.read_iar1_el1 = read_iar;
    cpu.write_eoir1_el1 = write_eoir;
    if (nusantara_arm64_ipi_mailbox_init(&mailbox, 1u, 0u) !=
        NUSANTARA_ARM64_IPI_OK)
        return fail("mailbox init");

    dispatch.mailbox = &mailbox;
    dispatch.sgi_intid = 3u;
    dispatch.message_context = &probe;
    dispatch.handle_message = handle_message;

    if (nusantara_arm64_irq_runtime_init(&runtime, &timer, &cpu, &scheduler,
            30u, 10u, 0, 0, 0) != NUSANTARA_ARM64_IRQ_RUNTIME_OK)
        return fail("IRQ runtime init");
    if (nusantara_arm64_irq_runtime_bind_ipi(&runtime, &dispatch,
            nusantara_arm64_ipi_handle_sgi) != NUSANTARA_ARM64_IRQ_RUNTIME_OK)
        return fail("bind IPI callback");

    __atomic_store_n(&mailbox.pending,
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_RESCHEDULE) |
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN),
        __ATOMIC_RELEASE);
    probe.iar = 3u;
    if (nusantara_arm64_irq_runtime_handle_one(&runtime) !=
        NUSANTARA_ARM64_IRQ_RUNTIME_IPI_HANDLED)
        return fail("SGI was not reported handled");
    if (probe.messages[NUSANTARA_ARM64_IPI_RESCHEDULE] != 1u ||
        probe.messages[NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN] != 1u)
        return fail("mailbox messages not dispatched");
    if (probe.eoi_count != 1u || probe.eoi != 3u)
        return fail("SGI interrupt token not EOI'd");

    __atomic_store_n(&mailbox.pending,
        UINT64_C(1) << NUSANTARA_ARM64_IPI_CALL_FUNCTION, __ATOMIC_RELEASE);
    probe.fail_message = NUSANTARA_ARM64_IPI_CALL_FUNCTION;
    probe.iar = 3u;
    if (nusantara_arm64_irq_runtime_handle_one(&runtime) !=
        NUSANTARA_ARM64_IRQ_RUNTIME_IPI_HANDLED)
        return fail("recognized retry message SGI status");
    if (nusantara_arm64_ipi_take_pending(&mailbox) !=
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_CALL_FUNCTION))
        return fail("failed callback message was not retained");

    probe.fail_message = -1;
    __atomic_store_n(&mailbox.pending,
        UINT64_C(1) << NUSANTARA_ARM64_IPI_CPU_STOP, __ATOMIC_RELEASE);
    probe.iar = 4u;
    if (nusantara_arm64_irq_runtime_handle_one(&runtime) !=
        NUSANTARA_ARM64_IRQ_RUNTIME_UNHANDLED)
        return fail("unexpected SGI ID accepted");
    if (nusantara_arm64_ipi_take_pending(&mailbox) !=
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_CPU_STOP))
        return fail("message lost on unexpected SGI ID");
    if (probe.eoi_count != 3u || probe.eoi != 4u)
        return fail("non-spurious SGI tokens not consistently EOI'd");

    /* Reinitialization must not retain a callback from the previous CPU runtime. */
    if (nusantara_arm64_irq_runtime_init(&runtime, &timer, &cpu, &scheduler,
            30u, 10u, 0, 0, 0) != NUSANTARA_ARM64_IRQ_RUNTIME_OK)
        return fail("IRQ runtime reinitialization");
    __atomic_store_n(&mailbox.pending,
        UINT64_C(1) << NUSANTARA_ARM64_IPI_RESCHEDULE, __ATOMIC_RELEASE);
    probe.iar = 3u;
    if (nusantara_arm64_irq_runtime_handle_one(&runtime) !=
        NUSANTARA_ARM64_IRQ_RUNTIME_UNHANDLED)
        return fail("stale IPI callback survived runtime reinitialization");
    if (nusantara_arm64_ipi_take_pending(&mailbox) !=
        (UINT64_C(1) << NUSANTARA_ARM64_IPI_RESCHEDULE))
        return fail("message consumed without a registered CPU-local handler");
    if (probe.eoi_count != 4u || probe.eoi != 3u)
        return fail("reinitialized runtime failed to EOI SGI");

    puts("Phase 183 SGI integration: PASS");
    return 0;
}
