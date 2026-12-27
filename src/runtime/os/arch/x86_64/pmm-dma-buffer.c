#include "pmm-dma-buffer.h"
#include <stddef.h>
#include <stdint.h>
#define PAGE UINT64_C(4096)
static uint64_t pages(uint32_t n){return ((uint64_t)n+PAGE-1u)/PAGE;}
static int free_run(nus_x86_64_pmm_dma_allocator *a,uint64_t pa,uint64_t n){
    if(nusantara_os_pmm_free_contiguous(a->pmm,pa,n)!=NUSANTARA_OS_PMM_OK){
        a->faulted=1u;
        return -1;
    }
    return 0;
}
int nus_x86_64_pmm_dma_allocator_init(nus_x86_64_pmm_dma_allocator *a,nusantara_os_physical_frame_allocator_t *p,const nus_x86_64_bootstrap_direct_map *m){
 if (!a || !p || !m) return -1;
 if (a->initialized == 1u || a->faulted) return -2;
 if(p->initialized!=1u||m->physical_limit<PAGE||m->virtual_base==0u)return -3;
 a->pmm=p;a->direct_map=m;a->initialized=1u;a->faulted=0u;return 0;
}
int nus_x86_64_pmm_dma_allocate(void *ctx,uint32_t len,uint32_t align,uint64_t max,nus_dma_buffer *b){
 nus_x86_64_pmm_dma_allocator *a=ctx;uint64_t n,bytes,limit,need,pa=0;uintptr_t va=0;int r;
 if (b == NULL) return -1;
 b->physical_address = 0u;
 b->virtual_address = (uintptr_t)0u;
 b->length = 0u;
 b->allocator_token = NULL;
 if(!a||a->initialized!=1u||!a->pmm||!a->direct_map||a->faulted)return -2;
 if(!len||len>NUS_DMA_MAX_ALLOCATION_BYTES||!align||(align&(align-1u)))return -3;
 n=pages(len);bytes=n*PAGE;need=align<PAGE?PAGE:align;limit=a->direct_map->physical_limit-1u;if(max<limit)limit=max;
 r=(int)nusantara_os_pmm_allocate_dma(a->pmm,n,need,0u,limit,&pa);if(r!=(int)NUSANTARA_OS_PMM_OK)return -4;
 r=nus_x86_64_bootstrap_direct_map_resolve_range(a->direct_map,pa,bytes,need,&va);
 if(r||!va){(void)free_run(a,pa,n);return -5;}
 b->physical_address=pa;b->virtual_address=va;b->length=len;b->allocator_token=a;return 0;
}
void nus_x86_64_pmm_dma_release(void *ctx,nus_dma_buffer *b){
 nus_x86_64_pmm_dma_allocator *a=ctx;uintptr_t expected=0;uint64_t n,bytes;
 if(!a||!b)return;
 if(a->initialized!=1u||!a->pmm||!a->direct_map||a->faulted||b->allocator_token!=a||!b->physical_address||!b->virtual_address||!b->length||b->length>NUS_DMA_MAX_ALLOCATION_BYTES){a->faulted=1u;return;}
 n=pages(b->length);bytes=n*PAGE;
 if(nus_x86_64_bootstrap_direct_map_resolve_range(a->direct_map,b->physical_address,bytes,PAGE,&expected)||expected!=b->virtual_address){a->faulted=1u;return;}
 if(free_run(a,b->physical_address,n))return;
 b->physical_address=0;b->virtual_address=0;b->length=0;b->allocator_token=NULL;
}
