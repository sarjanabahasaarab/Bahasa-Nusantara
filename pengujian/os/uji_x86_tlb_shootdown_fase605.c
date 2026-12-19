/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/x86-tlb-shootdown.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef struct fake_platform {
    uint64_t online, received_mask, received_address, received_generation, received_timeout;
    uint32_t cpu;
    unsigned int local_invalidations, remote_calls;
    int fail_remote;
} fake_platform;
static int get_online(void *c, uint64_t *m) { *m=((fake_platform *)c)->online; return 0; }
static int get_cpu(void *c, uint32_t *id) { *id=((fake_platform *)c)->cpu; return 0; }
static void local_invalidate(void *c, uint64_t a) {
    fake_platform *p=(fake_platform *)c; p->received_address=a; ++p->local_invalidations;
}
static int remote_wait(void *c,uint64_t m,uint64_t a,uint64_t g,uint64_t t) {
    fake_platform *p=(fake_platform *)c; ++p->remote_calls; p->received_mask=m;
    p->received_address=a; p->received_generation=g; p->received_timeout=t;
    return p->fail_remote;
}
int main(void) {
    fake_platform p={UINT64_C(0x0F),0u,0u,0u,0u,1u,0u,0u,0};
    nus_x86_64_tlb_shootdown_ops ops={&p,get_online,get_cpu,local_invalidate,remote_wait};
    int status=nus_x86_64_tlb_shootdown_page(&ops,UINT64_C(0xFFFF900000001000),7u,100u);
    assert(status==NUS_X86_64_TLB_SHOOTDOWN_OK);
    assert(p.local_invalidations==1u && p.remote_calls==1u);
    assert(p.received_mask==UINT64_C(0x0D));
    assert(p.received_address==UINT64_C(0xFFFF900000001000));
    assert(p.received_generation==7u && p.received_timeout==100u);
    p.fail_remote=1;
    status=nus_x86_64_tlb_shootdown_page(&ops,UINT64_C(0xFFFF900000002000),8u,100u);
    assert(status==NUS_X86_64_TLB_SHOOTDOWN_REMOTE_TIMEOUT);
    /* Failure is surfaced: caller must not reclaim affected page-table frames. */
    p.online=UINT64_C(0x02); p.remote_calls=0u;
    status=nus_x86_64_tlb_shootdown_page(&ops,UINT64_C(0xFFFF900000003000),9u,100u);
    assert(status==NUS_X86_64_TLB_SHOOTDOWN_OK && p.remote_calls==0u);
    assert(nus_x86_64_tlb_shootdown_page(&ops,0x1234u,10u,100u)==
        NUS_X86_64_TLB_SHOOTDOWN_INVALID_ARGUMENT);
    assert(nus_x86_64_tlb_shootdown_page(&ops,UINT64_C(0xFFFF900000004001),10u,100u)==
        NUS_X86_64_TLB_SHOOTDOWN_INVALID_ARGUMENT);
    assert(nus_x86_64_tlb_shootdown_page(&ops,UINT64_C(0xFFFF900000004000),0u,100u)==
        NUS_X86_64_TLB_SHOOTDOWN_INVALID_ARGUMENT);
    p.cpu=64u;
    assert(nus_x86_64_tlb_shootdown_page(&ops,UINT64_C(0xFFFF900000005000),11u,100u)==
        NUS_X86_64_TLB_SHOOTDOWN_BACKEND_FAILURE);
    puts("Phase 605 x86_64 TLB shootdown contract: PASS");
    return 0;
}
