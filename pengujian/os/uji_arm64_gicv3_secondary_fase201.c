/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "gicv3-secondary.h"

typedef struct mock {
 uint32_t waker;
 uint64_t typer;
 unsigned writes, sre, pmr, bpr, group, isb;
} mock_t;
static uint32_t rd32(void *p, uintptr_t a) { (void)a; return ((mock_t*)p)->waker; }
static void wr32(void *p, uintptr_t a, uint32_t v) {
 mock_t *m=(mock_t*)p; (void)a; m->waker=v; ++m->writes;
}
static uint64_t rd64(void *p, uintptr_t a) { (void)a; return ((mock_t*)p)->typer; }
static void wr64(void *p, uintptr_t a, uint64_t v) { (void)p;(void)a;(void)v; }
static void barrier(void *p) { (void)p; }
static void sre(void *p,uint64_t v) { (void)v; ++((mock_t*)p)->sre; }
static void pmr(void *p,uint64_t v) { (void)v; ++((mock_t*)p)->pmr; }
static void bpr(void *p,uint64_t v) { (void)v; ++((mock_t*)p)->bpr; }
static void group(void *p,uint64_t v) { (void)v; ++((mock_t*)p)->group; }
static uint32_t iar(void *p) { (void)p; return 1023u; }
static void eoir(void *p,uint32_t v) { (void)p;(void)v; }
static void isb(void *p) { ++((mock_t*)p)->isb; }

int main(void) {
 mock_t m={0};
 nusantara_gicv3_t primary, secondary, before, primary_before;
 nusantara_gicv3_cpu_interface_t cpu={&m,sre,pmr,bpr,group,iar,eoir,isb};
 memset(&primary,0,sizeof(primary)); memset(&secondary,0xa5,sizeof(secondary));
 primary.mmio=(nusantara_gicv3_mmio_t){&m,rd32,wr32,rd64,wr64,barrier};
 primary.distributor_base=0x08000000u; primary.interrupt_count=256u;
 primary.poll_limit=4u; primary.distributor_ready=1u;
 primary_before=primary;
 m.waker=NUSANTARA_GICR_WAKER_CHILDREN_ASLEEP;
 m.typer=(UINT64_C(1)<<NUSANTARA_GICR_TYPER_LAST) |
         (UINT64_C(1)<<NUSANTARA_GICR_TYPER_AFFINITY_SHIFT);
 assert(nusantara_gicv3_secondary_cpu_init(&primary,0x080a0000u,
   NUSANTARA_GICR_FRAME_BYTES,1u,rd64,&m,&cpu,&secondary)==NUSANTARA_GICV3_OK);
 assert(secondary.distributor_ready==1u && secondary.redistributor_ready==1u &&
        secondary.cpu_interface_ready==1u && secondary.redistributor_base==0x080a0000u);
 assert(m.waker==0u && m.sre==1u && m.pmr==1u && m.bpr==1u &&
        m.group==1u && m.isb==2u);
 assert(memcmp(&primary_before,&primary,sizeof(primary))==0);

 before=secondary;
 m.waker=NUSANTARA_GICR_WAKER_CHILDREN_ASLEEP;
 assert(nusantara_gicv3_secondary_cpu_init(&primary,0x080a0000u,
   NUSANTARA_GICR_FRAME_BYTES,1u,rd64,&m,&cpu,&secondary)==NUSANTARA_GICV3_TIMEOUT);
 assert(memcmp(&before,&secondary,sizeof(before))==0);

 assert(nusantara_gicv3_secondary_cpu_init(&primary,0x080a0000u,
   NUSANTARA_GICR_FRAME_BYTES,2u,rd64,&m,&cpu,&secondary)==
   NUSANTARA_GICV3_REDISTRIBUTOR_NOT_FOUND);
 assert(memcmp(&before,&secondary,sizeof(before))==0);

 m.typer=(UINT64_C(1)<<NUSANTARA_GICR_TYPER_LAST) |
         NUSANTARA_GICR_TYPER_VLPIS |
         (UINT64_C(1)<<NUSANTARA_GICR_TYPER_AFFINITY_SHIFT);
 assert(nusantara_gicv3_secondary_cpu_init(&primary,0x080a0000u,
   0x30000u,2u,rd64,&m,&cpu,&secondary)==
   NUSANTARA_GICV3_REDISTRIBUTOR_REGION_TRUNCATED);
 assert(memcmp(&before,&secondary,sizeof(before))==0);

 assert(nusantara_gicv3_secondary_cpu_init(&primary,0x080a0000u,
   NUSANTARA_GICR_FRAME_BYTES,1u,rd64,&m,0,&secondary)==
   NUSANTARA_GICV3_INVALID_ARGUMENT);
 assert(memcmp(&before,&secondary,sizeof(before))==0);
 primary.distributor_ready=0u;
 assert(nusantara_gicv3_secondary_cpu_init(&primary,0x080a0000u,
   NUSANTARA_GICR_FRAME_BYTES,1u,rd64,&m,&cpu,&secondary)==
   NUSANTARA_GICV3_INVALID_ARGUMENT);
 assert(memcmp(&before,&secondary,sizeof(before))==0);
 puts("Phase 201: per-CPU GICv3 secondary initialization: PASS");
 return 0;
}
