/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fdt-gicv3-secondary-batch.h"

typedef struct mock {
    uintptr_t matching_region;
    uint64_t target_mpidr;
    uint32_t waker;
    size_t read_calls;
    size_t dispatch_calls;
} mock_t;

static uint32_t rd32(void *p, uintptr_t a) { (void)a; return ((mock_t *)p)->waker; }
static void wr32(void *p, uintptr_t a, uint32_t v) { (void)a; ((mock_t *)p)->waker = v & ~NUSANTARA_GICR_WAKER_CHILDREN_ASLEEP; }
static uint64_t rd64(void *p, uintptr_t a)
{
    mock_t *m=(mock_t *)p;
    ++m->read_calls;
    if (a == m->matching_region + NUSANTARA_GICR_TYPER)
        return (m->target_mpidr << NUSANTARA_GICR_TYPER_AFFINITY_SHIFT) |
               NUSANTARA_GICR_TYPER_LAST;
    return NUSANTARA_GICR_TYPER_LAST;
}
static void wr64(void *p, uintptr_t a, uint64_t v) { (void)p;(void)a;(void)v; }
static void barrier(void *p) { (void)p; }
static void reg_write(void *p, uint64_t v) { (void)p;(void)v; }
static uint32_t iar(void *p) { (void)p; return 1023u; }
static void eoir(void *p, uint32_t v) { (void)p;(void)v; }
static void isb(void *p) { (void)p; }

static nusantara_gicv3_status_t dispatch(
    void *context, uint64_t mpidr, const nusantara_gicv3_t *primary,
    uintptr_t region, uintptr_t region_size, nusantara_gicv3_read64_fn read64,
    void *read_context, const nusantara_gicv3_cpu_interface_t *cpu,
    nusantara_gicv3_t *output)
{
    mock_t *m=(mock_t *)context;
    ++m->dispatch_calls;
    assert(mpidr == m->target_mpidr);
    return nusantara_gicv3_secondary_cpu_init(primary, region, region_size,
        mpidr, read64, read_context, cpu, output);
}

static _Alignas(64) nusantara_arm64_secondary_boot_t boot;
static _Alignas(16) nusantara_arm64_percpu_t percpu;

int main(void)
{
    mock_t m={0};
    nusantara_gicv3_t primary, output, untouched;
    nusantara_gicv3_cpu_interface_t cpu={&m,reg_write,reg_write,reg_write,
        reg_write,iar,eoir,isb};
    const nusantara_arm64_fdt_gicv3_region_t regions[2]={
        {UINT64_C(0x080a0000),UINT64_C(0x20000)},
        {UINT64_C(0x08100000),UINT64_C(0x20000)}
    };
    nusantara_gicv3_secondary_batch_item_t item;
    size_t initialized=7u, failed=7u;

    memset(&primary,0,sizeof(primary));
    primary.mmio=(nusantara_gicv3_mmio_t){&m,rd32,wr32,rd64,wr64,barrier};
    primary.distributor_base=UINT64_C(0x08000000);
    primary.interrupt_count=256u;
    primary.poll_limit=8u;
    primary.distributor_ready=1u;
    memset(&output,0xa5,sizeof(output));
    assert(nusantara_arm64_percpu_prepare(&percpu,1u)==NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(&percpu,(void *)(uintptr_t)1u,
        (void *)(uintptr_t)2u,(void *)(uintptr_t)3u,0x9000u)==NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(&percpu)==NUSANTARA_ARM64_PERCPU_OK);
    m.target_mpidr=UINT64_C(0x00000001);
    assert(nusantara_arm64_secondary_prepare(&boot,1u,m.target_mpidr,
        0xa000u,&percpu)==NUSANTARA_ARM64_SECONDARY_PREPARED);
    nusantara_arm64_secondary_bootstrap((uint64_t)(uintptr_t)&boot);
    assert(nusantara_arm64_secondary_get_state(&boot)==NUSANTARA_ARM64_SECONDARY_ONLINE);
    item=(nusantara_gicv3_secondary_batch_item_t){&boot,&output};
    m.matching_region=(uintptr_t)regions[1].base;
    m.waker=NUSANTARA_GICR_WAKER_CHILDREN_ASLEEP;

    assert(nusantara_arm64_fdt_gicv3_secondary_cpu_batch_init(
        &primary,regions,2u,rd64,&m,&cpu,dispatch,&m,&item,1u,
        &initialized,&failed)==NUSANTARA_GICV3_SECONDARY_BATCH_OK);
    assert(initialized==1u && failed==SIZE_MAX);
    assert(m.dispatch_calls==2u && output.redistributor_base==regions[1].base);
    assert(output.cpu_interface_ready==1u && output.redistributor_ready==1u);

    /* Invalid later region is rejected before even the first dispatch. */
    untouched=output;
    {
        nusantara_arm64_fdt_gicv3_region_t invalid[2]={
            regions[0],{UINT64_C(0x08110000),UINT64_C(0x1000)}
        };
        const size_t calls=m.dispatch_calls;
        initialized=9u; failed=9u;
        assert(nusantara_arm64_fdt_gicv3_secondary_cpu_batch_init(
            &primary,invalid,2u,rd64,&m,&cpu,dispatch,&m,&item,1u,
            &initialized,&failed)==NUSANTARA_GICV3_SECONDARY_BATCH_INVALID_ARGUMENT);
        assert(m.dispatch_calls==calls && initialized==0u && failed==SIZE_MAX);
        assert(memcmp(&output,&untouched,sizeof(output))==0);
    }

    puts("Phase 205: FDT multi-region GICv3 secondary batch: PASS");
    return 0;
}
