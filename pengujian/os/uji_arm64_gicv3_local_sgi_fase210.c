/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "gicv3.h"

typedef struct mmio_probe {
    uintptr_t address[8];
    uint32_t value[8];
    size_t count;
    size_t barriers;
} mmio_probe_t;

static size_t locate(mmio_probe_t *p, uintptr_t address)
{
    for (size_t i = 0u; i < p->count; ++i)
        if (p->address[i] == address)
            return i;
    assert(p->count < 8u);
    p->address[p->count] = address;
    p->value[p->count] = 0u;
    return p->count++;
}

static uint32_t read32(void *context, uintptr_t address)
{
    mmio_probe_t *p = context;
    return p->value[locate(p, address)];
}

static void write32(void *context, uintptr_t address, uint32_t value)
{
    mmio_probe_t *p = context;
    p->value[locate(p, address)] = value;
}

static uint64_t read64(void *context, uintptr_t address)
{
    (void)context;
    (void)address;
    return 0u;
}

static void write64(void *context, uintptr_t address, uint64_t value)
{
    (void)context;
    (void)address;
    (void)value;
}

static void barrier(void *context)
{
    ++((mmio_probe_t *)context)->barriers;
}

int main(void)
{
    mmio_probe_t probe = {0};
    nusantara_gicv3_t gic;
    nusantara_gicv3_mmio_t mmio = {
        &probe, read32, write32, read64, write64, barrier
    };
    const uintptr_t redist = 0x080a0000u;
    memset(&gic, 0, sizeof(gic));
    gic.mmio = mmio;
    gic.distributor_ready = 1u;
    gic.redistributor_ready = 1u;
    gic.redistributor_base = redist;

    /* Preserve neighboring SGI group and priority bits. */
    write32(&probe, redist + NUSANTARA_GICR_IGROUPR0, 0x80000000u);
    write32(&probe, redist + NUSANTARA_GICR_IPRIORITYR + 4u, 0x11223344u);
    assert(nusantara_gicv3_enable_sgi(&gic, 5u) == NUSANTARA_GICV3_OK);
    assert(read32(&probe, redist + NUSANTARA_GICR_IGROUPR0) ==
        (0x80000000u | (1u << 5u)));
    assert(read32(&probe, redist + NUSANTARA_GICR_IPRIORITYR + 4u) ==
        0x1122a044u);
    assert(read32(&probe, redist + NUSANTARA_GICR_ISENABLER0) ==
        (1u << 5u));
    assert(probe.barriers == 2u);

    assert(nusantara_gicv3_enable_sgi(&gic, 15u) == NUSANTARA_GICV3_OK);
    assert(nusantara_gicv3_enable_sgi(&gic, 16u) ==
        NUSANTARA_GICV3_INVALID_IRQ);
    gic.redistributor_ready = 0u;
    assert(nusantara_gicv3_enable_sgi(&gic, 1u) ==
        NUSANTARA_GICV3_NOT_INITIALIZED);
    puts("Phase 210: local GICv3 SGI configuration contract passed.");
    return 0;
}
