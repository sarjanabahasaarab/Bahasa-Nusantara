/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/bootstrap-dma-buffer.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef struct fake_pmm { uint64_t next; uint64_t freed[8]; uint32_t count; uint8_t noncontiguous; } fake_pmm;
static uint64_t alloc_frame(void *opaque) {
    fake_pmm *p = opaque;
    uint64_t value = p->next;
    p->next += p->noncontiguous ? 8192u : 4096u;
    return value;
}
static uint64_t free_frame(uint64_t frame) { (void)frame; return 1u; }
static fake_pmm *active_pmm;
static uint64_t alloc_adapter(void) { return alloc_frame(active_pmm); }
static uint64_t free_adapter(uint64_t frame) {
    (void)frame;
    ++active_pmm->count;
    return 1u;
}
int main(void) {
    fake_pmm fake = {UINT64_C(0x300000),{0},0u,0u};
    nus_x86_64_bootstrap_direct_map map = {0};
    nus_x86_64_bootstrap_dma_allocator allocator = {0};
    nus_dma_constraints c = {8192u,4096u,0u,UINT64_C(0xFFFFFFFF)};
    nus_dma_buffer buffer;
    active_pmm = &fake;
    assert(nus_x86_64_bootstrap_direct_map_init(&map) == 0);
    assert(nus_x86_64_bootstrap_dma_allocator_init(
        &allocator, alloc_adapter, free_adapter, &map) == 0);
    assert(nus_dma_buffer_acquire(&c,nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,&allocator,&buffer)==0);
    assert(buffer.physical_address==UINT64_C(0x300000));
    assert(buffer.virtual_address==(uintptr_t)(map.virtual_base+UINT64_C(0x300000)));
    assert(fake.next==UINT64_C(0x302000));
    nus_dma_buffer_release(nus_x86_64_bootstrap_dma_release,&allocator,&buffer);
    assert(buffer.virtual_address==0u && fake.count==2u && !allocator.faulted);

    fake.next=UINT64_C(0x400000);fake.noncontiguous=1u;fake.count=0u;
    assert(nus_dma_buffer_acquire(&c,nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,&allocator,&buffer)==-4);
    assert(fake.count==2u && !allocator.faulted);

    c.length=4096u;c.alignment=4096u;c.max_physical_address=UINT64_C(0x2FFFFF);
    fake.next=UINT64_C(0x300000);fake.noncontiguous=0u;
    assert(nus_dma_buffer_acquire(&c,nus_x86_64_bootstrap_dma_allocate,
        nus_x86_64_bootstrap_dma_release,&allocator,&buffer)==-4);
    assert(fake.count==3u && !allocator.faulted);
    (void)free_frame;
    puts("[LULUS] Phase 650 bootstrap PMM DMA contiguous-buffer adapter.");
    return 0;
}
