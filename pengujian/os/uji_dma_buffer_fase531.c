#include "../../src/runtime/os/arch/x86_64/dma-buffer.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct fake_allocator{_Alignas(64) uint8_t memory[4096];uint64_t physical;uint32_t length;unsigned allocations,releases;int fail,fail_release;}fake_allocator;
static int fake_allocate(void *ctx,uint32_t len,uint32_t align,uint64_t max,nus_dma_buffer *b){fake_allocator *a=ctx;(void)align;(void)max;++a->allocations;if(a->fail)return -1;b->physical_address=a->physical;b->virtual_address=(uintptr_t)a->memory;b->length=a->length==0u?len:a->length;b->allocator_token=a;return 0;}
static void fake_release(void *ctx,nus_dma_buffer *b){fake_allocator *a=ctx;++a->releases;if(a->fail_release)return;b->physical_address=0u;b->virtual_address=(uintptr_t)0u;b->length=0u;b->allocator_token=NULL;}
static void reset(fake_allocator *a){memset(a,0,sizeof(*a));a->physical=UINT64_C(0x200000);}
int main(void){fake_allocator a;nus_dma_constraints c={512u,64u,4096u,UINT64_C(0xFFFFFFFF)};nus_dma_buffer b;reset(&a);assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==0);assert(b.length==512u&&b.physical_address==UINT64_C(0x200000)&&b.virtual_address==(uintptr_t)a.memory);assert(a.allocations==1u&&a.releases==0u);assert(nus_dma_buffer_release(fake_release,&a,&b)==0);assert(a.releases==1u&&b.virtual_address==(uintptr_t)0u);
reset(&a);assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==0);{nus_dma_buffer original=b;a.fail_release=1;assert(nus_dma_buffer_release(fake_release,&a,&b)==-3);assert(memcmp(&b,&original,sizeof(b))==0);a.fail_release=0;assert(nus_dma_buffer_release(fake_release,&a,&b)==0);assert(b.physical_address==0u&&b.virtual_address==0u&&b.length==0u&&b.allocator_token==NULL);}
reset(&a);a.physical=UINT64_C(0x2000F00);assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-5);assert(a.releases==1u&&b.virtual_address==0u);
reset(&a);a.physical=UINT64_C(0x100000000);assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-5);assert(a.releases==1u);
reset(&a);a.physical=UINT64_MAX-UINT64_C(0xFF);c.length=512u;assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-5);assert(a.releases==1u);
reset(&a);a.length=256u;assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-5);assert(a.releases==1u);
reset(&a);a.physical=UINT64_C(0x100000000);a.fail_release=1;assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-6);assert(b.physical_address==a.physical&&b.virtual_address==(uintptr_t)a.memory&&b.allocator_token==&a);a.fail_release=0;assert(nus_dma_buffer_release(fake_release,&a,&b)==0);
reset(&a);c.alignment=48u;assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-2);assert(a.allocations==0u);reset(&a);c.alignment=64u;c.length=8192u;c.boundary=4096u;assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-2);assert(a.allocations==0u);reset(&a);c.length=512u;a.fail=1;assert(nus_dma_buffer_acquire(&c,fake_allocate,fake_release,&a,&b)==-4);assert(a.releases==0u);
{nus_dma_buffer x={UINT64_C(0x300000),(uintptr_t)0x100000u,128u,NULL},y={UINT64_C(0x300080),(uintptr_t)0x200000u,128u,NULL};assert(nus_dma_buffers_disjoint(&x,&y)==1);y.physical_address=UINT64_C(0x30007F);assert(nus_dma_buffers_disjoint(&x,&y)==0);y.physical_address=UINT64_C(0x400000);y.virtual_address=(uintptr_t)0x10007Fu;assert(nus_dma_buffers_disjoint(&x,&y)==0);y.virtual_address=(uintptr_t)0x200000u;y.physical_address=UINT64_MAX-15u;y.length=32u;assert(nus_dma_buffers_disjoint(&x,&y)==-1);assert(nus_dma_buffers_disjoint(&x,NULL)==-1);}
puts("[LULUS] Phase 531 DMA ownership release and retry contract");return 0;}
