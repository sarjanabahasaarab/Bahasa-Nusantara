/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "smp-ipi-mpidr.h"
#include "percpu.h"

typedef struct probe {
    uintptr_t addresses[8];
    uint32_t values[8];
    size_t count;
    size_t barriers;
    uint64_t mpidr;
    int reader_ok;
} probe_t;

static size_t slot(probe_t *p, uintptr_t address)
{
    for (size_t i = 0u; i < p->count; ++i)
        if (p->addresses[i] == address)
            return i;
    assert(p->count < 8u);
    p->addresses[p->count] = address;
    p->values[p->count] = 0u;
    return p->count++;
}

static uint32_t read32(void *context, uintptr_t address)
{
    probe_t *p = context;
    return p->values[slot(p, address)];
}

static void write32(void *context, uintptr_t address, uint32_t value)
{
    probe_t *p = context;
    p->values[slot(p, address)] = value;
}

static void barrier(void *context)
{
    ++((probe_t *)context)->barriers;
}

static int read_mpidr(void *context, uint64_t *mpidr)
{
    probe_t *p = context;
    if (!p->reader_ok)
        return 0;
    *mpidr = p->mpidr;
    return 1;
}

static int handle_ipi(void *context, uint32_t intid)
{
    *(uint32_t *)context = intid;
    return 1;
}

int main(void)
{
    static _Alignas(64) nusantara_arm64_percpu_t cpu;
    static _Alignas(64) nusantara_arm64_ipi_mailbox_t mailbox;
    probe_t p = {0};
    nusantara_arm64_irq_runtime_t runtime;
    nusantara_gicv3_t gic;
    nusantara_gicv3_mmio_t mmio = {&p, read32, write32, 0, 0, barrier};
    uint32_t seen = UINT32_MAX;

    memset(&runtime, 0, sizeof(runtime));
    memset(&gic, 0, sizeof(gic));
    assert(nusantara_arm64_percpu_prepare(&cpu, 3u) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(&cpu, &runtime, &runtime, &runtime,
        0x9000u) == NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(&cpu) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_set_current(&cpu) ==
        NUSANTARA_ARM64_PERCPU_OK);

    /* Aff3=1, Aff2=2, Aff1=3, Aff0=4. */
    p.mpidr = UINT64_C(0x0000000100020304);
    p.reader_ok = 1;
    assert(nusantara_arm64_ipi_mailbox_init(&mailbox, 3u, p.mpidr) ==
        NUSANTARA_ARM64_IPI_OK);
    runtime.initialized = 1u;
    gic.mmio = mmio;
    gic.distributor_ready = 1u;
    gic.redistributor_ready = 1u;
    gic.cpu_interface_ready = 1u;
    gic.redistributor_base = 0x100000u;

    /* A matching logical ID cannot override a hardware MPIDR mismatch. */
    p.mpidr = UINT64_C(0x0000000100020305);
    assert(nusantara_arm64_smp_ipi_enable_verified_current(
        &runtime, &gic, &mailbox, 3u, 6u, &seen, handle_ipi,
        read_mpidr, &p) == NUSANTARA_ARM64_SMP_IPI_MPIDR_MISMATCH);
    assert(runtime.ipi_handler == 0);
    assert(read32(&p, gic.redistributor_base + NUSANTARA_GICR_ISENABLER0) ==
        0u);
    assert(seen == UINT32_MAX);

    /* A failed hardware identity read must also leave local IPI state untouched. */
    p.reader_ok = 0;
    assert(nusantara_arm64_smp_ipi_enable_verified_current(
        &runtime, &gic, &mailbox, 3u, 6u, &seen, handle_ipi,
        read_mpidr, &p) == NUSANTARA_ARM64_SMP_IPI_MPIDR_READ_FAILED);
    assert(runtime.ipi_handler == 0);
    assert(read32(&p, gic.redistributor_base + NUSANTARA_GICR_ISENABLER0) ==
        0u);

    /* Correct affinity is the only path allowed to bind and enable the SGI. */
    p.reader_ok = 1;
    p.mpidr = UINT64_C(0x0000000100020304);
    assert(nusantara_arm64_smp_ipi_enable_verified_current(
        &runtime, &gic, &mailbox, 3u, 5u, &seen, handle_ipi,
        read_mpidr, &p) == NUSANTARA_ARM64_SMP_IPI_MPIDR_OK);
    assert(runtime.ipi_handler == handle_ipi);
    assert(read32(&p, gic.redistributor_base + NUSANTARA_GICR_ISENABLER0) ==
        (1u << 5u));

    puts("Phase 212: MPIDR-verified local IPI activation contract passed.");
    return 0;
}
