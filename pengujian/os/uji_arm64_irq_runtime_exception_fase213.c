/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "irq-runtime-exception.h"

typedef struct probe {
    uint32_t iar;
    uint32_t eoir;
    uint32_t eoir_count;
    uint32_t handled;
} probe_t;

static uint32_t read_iar(void *context)
{
    return ((probe_t *)context)->iar;
}

static void write_eoir(void *context, uint32_t token)
{
    probe_t *p = context;
    p->eoir = token;
    ++p->eoir_count;
}

static int handle_ipi(void *context, uint32_t intid)
{
    probe_t *p = context;
    p->handled = intid + 1u;
    return 1;
}

int main(void)
{
    probe_t p = {0};
    nusantara_arm64_exception_frame_t frame;
    nusantara_arm64_irq_runtime_t runtime;
    nusantara_gicv3_cpu_interface_t cpu = {0};

    memset(&frame, 0, sizeof(frame));
    memset(&runtime, 0, sizeof(runtime));
    p.iar = 4u;
    cpu.context = &p;
    cpu.read_iar1_el1 = read_iar;
    cpu.write_eoir1_el1 = write_eoir;

    runtime.timer = (nusantara_arm64_generic_timer_t *)(uintptr_t)1u;
    runtime.cpu_interface = &cpu;
    runtime.scheduler = (nusantara_os_scheduler_t *)(uintptr_t)1u;
    runtime.initialized = 1u;
    runtime.ipi_context = &p;
    runtime.ipi_handler = handle_ipi;

    frame.vector = 5u;
    assert(nusantara_arm64_irq_runtime_exception_dispatch(&runtime, &frame)
        == &frame);
    assert(p.handled == 5u);
    assert(p.eoir_count == 1u);
    assert(p.eoir == 4u);

    frame.vector = 8u;
    assert(nusantara_arm64_irq_runtime_exception_dispatch(&runtime, &frame)
        == 0);
    assert(nusantara_arm64_irq_runtime_exception_dispatch(0, &frame) == 0);

    /* GIC spurious INTID is returned without EOI, but frame remains valid. */
    p.iar = 1023u;
    frame.vector = 9u;
    assert(nusantara_arm64_irq_runtime_exception_dispatch(&runtime, &frame)
        == &frame);
    assert(p.eoir_count == 1u);

    puts("Phase 213: IRQ exception/runtime bridge contract passed.");
    return 0;
}
