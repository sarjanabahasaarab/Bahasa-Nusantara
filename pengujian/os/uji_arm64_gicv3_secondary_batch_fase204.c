/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "gicv3-secondary-batch.h"

typedef struct mock {
    uint64_t typer;
    uint32_t waker;
    size_t dispatches;
    uint64_t fail_mpidr;
} mock_t;

static uint32_t rd32(void *p, uintptr_t a) { (void)a; return ((mock_t *)p)->waker; }
static void wr32(void *p, uintptr_t a, uint32_t v) { (void)a; ((mock_t *)p)->waker = v & ~NUSANTARA_GICR_WAKER_CHILDREN_ASLEEP; }
static uint64_t rd64(void *p, uintptr_t a) { (void)a; return ((mock_t *)p)->typer; }
static void wr64(void *p, uintptr_t a, uint64_t v) { (void)p;(void)a;(void)v; }
static void barrier(void *p) { (void)p; }
static void reg_write(void *p, uint64_t v) { (void)v;(void)p; }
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
    ++m->dispatches;
    if (mpidr == m->fail_mpidr) return NUSANTARA_GICV3_TIMEOUT;
    m->typer = (m->typer & ~
        (UINT64_C(0xffffffff) << NUSANTARA_GICR_TYPER_AFFINITY_SHIFT)) |
        ((mpidr & UINT64_C(0xffffffff)) <<
         NUSANTARA_GICR_TYPER_AFFINITY_SHIFT);
    return nusantara_gicv3_secondary_cpu_init(primary, region, region_size,
        mpidr, read64, read_context, cpu, output);
}

static _Alignas(64) nusantara_arm64_secondary_boot_t boots[2];
static _Alignas(16) nusantara_arm64_percpu_t cpus[2];

static void make_online(size_t i, uint64_t mpidr)
{
    assert(nusantara_arm64_percpu_prepare(&cpus[i], (uint32_t)i+1u) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(&cpus[i], (void *)(uintptr_t)1u,
        (void *)(uintptr_t)2u, (void *)(uintptr_t)3u, 0x9000u+i*0x1000u) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(&cpus[i]) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_secondary_prepare(&boots[i], (uint32_t)i+1u,
        mpidr, 0xa000u+i*0x1000u, &cpus[i]) ==
        NUSANTARA_ARM64_SECONDARY_PREPARED);
    nusantara_arm64_secondary_bootstrap((uint64_t)(uintptr_t)&boots[i]);
    assert(nusantara_arm64_secondary_get_state(&boots[i]) ==
        NUSANTARA_ARM64_SECONDARY_ONLINE);
}

int main(void)
{
    mock_t m={0};
    nusantara_gicv3_t primary, outputs[2], before;
    nusantara_gicv3_cpu_interface_t cpu={&m,reg_write,reg_write,reg_write,
        reg_write,iar,eoir,isb};
    nusantara_gicv3_secondary_batch_item_t items[2];
    size_t initialized=99u, failed=99u;

    memset(&primary,0,sizeof(primary));
    primary.mmio=(nusantara_gicv3_mmio_t){&m,rd32,wr32,rd64,wr64,barrier};
    primary.distributor_base=0x08000000u;
    primary.poll_limit=8u;
    primary.distributor_ready=1u;
    memset(outputs,0xa5,sizeof(outputs));
    make_online(0u,1u); make_online(1u,2u);
    items[0]=(nusantara_gicv3_secondary_batch_item_t){&boots[0],&outputs[0]};
    items[1]=(nusantara_gicv3_secondary_batch_item_t){&boots[1],&outputs[1]};
    m.typer=(UINT64_C(1)<<NUSANTARA_GICR_TYPER_LAST) |
        (UINT64_C(1)<<NUSANTARA_GICR_TYPER_AFFINITY_SHIFT);
    m.waker=NUSANTARA_GICR_WAKER_CHILDREN_ASLEEP;
    m.fail_mpidr=UINT64_MAX;

    assert(nusantara_gicv3_secondary_cpu_batch_init(&primary,0x080a0000u,
        NUSANTARA_GICR_FRAME_BYTES,rd64,&m,&cpu,dispatch,&m,items,2u,
        &initialized,&failed)==NUSANTARA_GICV3_SECONDARY_BATCH_OK);
    assert(initialized==2u && failed==SIZE_MAX && m.dispatches==2u);
    assert(outputs[0].cpu_interface_ready && outputs[1].cpu_interface_ready);
    assert(outputs[0].redistributor_base==0x080a0000u);

    /* Preflight rejects duplicate target before any dispatch. */
    {
        mock_t untouched=m;
        items[1].boot=&boots[0];
        initialized=9u; failed=9u;
        assert(nusantara_gicv3_secondary_cpu_batch_init(&primary,0x080a0000u,
            NUSANTARA_GICR_FRAME_BYTES,rd64,&m,&cpu,dispatch,&untouched,
            items,2u,&initialized,&failed)==
            NUSANTARA_GICV3_SECONDARY_BATCH_DUPLICATE_CPU);
        assert(untouched.dispatches==m.dispatches && initialized==0u &&
            failed==SIZE_MAX);
        items[1].boot=&boots[1];
    }

    /* A failed second CPU leaves the completed first output intact. */
    {
        nusantara_gicv3_t saved=outputs[0];
        memset(outputs,0x5a,sizeof(outputs));
        before=outputs[1];
        m.fail_mpidr=2u;
        initialized=0u; failed=SIZE_MAX;
        assert(nusantara_gicv3_secondary_cpu_batch_init(&primary,0x080a0000u,
            NUSANTARA_GICR_FRAME_BYTES,rd64,&m,&cpu,dispatch,&m,items,2u,
            &initialized,&failed)==
            NUSANTARA_GICV3_SECONDARY_BATCH_INIT_FAILED);
        assert(initialized==1u && failed==1u);
        assert(outputs[0].cpu_interface_ready==saved.cpu_interface_ready);
        assert(memcmp(&outputs[1],&before,sizeof(before))==0);
    }

    /* Offline descriptors are rejected before dispatch. */
    {
        boots[1].state=NUSANTARA_ARM64_SECONDARY_PREPARED;
        const size_t calls=m.dispatches;
        initialized=7u; failed=7u;
        assert(nusantara_gicv3_secondary_cpu_batch_init(&primary,0x080a0000u,
            NUSANTARA_GICR_FRAME_BYTES,rd64,&m,&cpu,dispatch,&m,items,2u,
            &initialized,&failed)==
            NUSANTARA_GICV3_SECONDARY_BATCH_CPU_NOT_ONLINE);
        assert(m.dispatches==calls && initialized==0u && failed==SIZE_MAX);
    }

    puts("Phase 204: GICv3 secondary batch init: PASS");
    return 0;
}
