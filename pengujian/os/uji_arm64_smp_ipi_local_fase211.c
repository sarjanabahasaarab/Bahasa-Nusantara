/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "smp-ipi-local.h"
#include "percpu.h"

static uint32_t regs[4];
static size_t barriers;

static uint32_t read32(void *context, uintptr_t address)
{
    (void)context;
    return regs[(address >> 2u) & 3u];
}

static void write32(void *context, uintptr_t address, uint32_t value)
{
    (void)context;
    regs[(address >> 2u) & 3u] = value;
}

static void barrier(void *context)
{
    (void)context;
    ++barriers;
}

static int ipi_handler(void *context, uint32_t intid)
{
    uint32_t *seen = context;
    *seen = intid + 1u;
    return 1;
}

int main(void)
{
    static _Alignas(64) nusantara_arm64_percpu_t cpu;
    static _Alignas(64) nusantara_arm64_ipi_mailbox_t mailbox;
    nusantara_arm64_irq_runtime_t runtime;
    nusantara_gicv3_t gic;
    nusantara_gicv3_mmio_t mmio = {
        0, read32, write32, 0, 0, barrier
    };
    uint32_t seen = 0u;

    memset(&runtime, 0, sizeof(runtime));
    memset(&gic, 0, sizeof(gic));
    memset(regs, 0, sizeof(regs));
    assert(nusantara_arm64_percpu_prepare(&cpu, 2u) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(&cpu, &runtime, &runtime,
        &runtime, 0x8000u) == NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(&cpu) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_set_current(&cpu) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_ipi_mailbox_init(&mailbox, 2u, 0x102u) ==
        NUSANTARA_ARM64_IPI_OK);

    runtime.initialized = 1u;
    gic.mmio = mmio;
    gic.distributor_ready = 1u;
    gic.redistributor_ready = 1u;
    gic.cpu_interface_ready = 1u;
    gic.redistributor_base = 0x1000u;

    assert(nusantara_arm64_smp_ipi_local_enable(&runtime, &gic, &mailbox,
        2u, 3u, &seen, ipi_handler) == NUSANTARA_ARM64_SMP_IPI_LOCAL_OK);
    assert(runtime.ipi_handler == ipi_handler);
    assert(runtime.ipi_context == &seen);
    assert(barriers == 2u);

    assert(nusantara_arm64_smp_ipi_local_enable(&runtime, &gic, &mailbox,
        1u, 3u, &seen, ipi_handler) ==
        NUSANTARA_ARM64_SMP_IPI_LOCAL_WRONG_CPU);
    assert(nusantara_arm64_smp_ipi_local_enable(&runtime, &gic, &mailbox,
        2u, 16u, &seen, ipi_handler) ==
        NUSANTARA_ARM64_SMP_IPI_LOCAL_INVALID_ARGUMENT);
    gic.redistributor_ready = 0u;
    assert(nusantara_arm64_smp_ipi_local_enable(&runtime, &gic, &mailbox,
        2u, 3u, &seen, ipi_handler) ==
        NUSANTARA_ARM64_SMP_IPI_LOCAL_NOT_READY);

    puts("Phase 211: local IPI handler/SGI activation contract passed.");
    return 0;
}
