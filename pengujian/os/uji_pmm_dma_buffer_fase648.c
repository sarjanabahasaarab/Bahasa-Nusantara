#include "../../src/runtime/os/arch/x86_64/pmm-dma-buffer.h"
#include "../../src/runtime/os/arch/x86_64/dma-sync-native.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void){
 const nusantara_os_memory_extent_t ex[]={{UINT64_C(0x100000),UINT64_C(0x100000)}};
 uint8_t bitmap[64];nusantara_os_physical_frame_allocator_t pmm;
 nus_x86_64_bootstrap_direct_map map={0};nus_x86_64_pmm_dma_allocator a={0};
 nus_dma_constraints c={5000u,16384u,0u,UINT64_C(0xFFFFFFFF)};
 nus_dma_buffer b; nus_dma_sync_ops sync;uint64_t free0;
 memset(bitmap,0xFF,sizeof(bitmap));memset(&b,0,sizeof(b));
 assert(nusantara_os_pmm_init(&pmm,ex,1u,bitmap,sizeof(bitmap))==NUSANTARA_OS_PMM_OK);
 assert(nus_x86_64_bootstrap_direct_map_init(&map)==0);
 assert(nus_x86_64_pmm_dma_allocator_init(&a,&pmm,&map)==0);
 free0=nusantara_os_pmm_free_frames(&pmm);
 assert(nus_dma_buffer_acquire(&c,nus_x86_64_pmm_dma_allocate,nus_x86_64_pmm_dma_release,&a,&b)==0);
 assert(b.length==5000u&&b.physical_address&&(b.physical_address&16383u)==0u);
 assert(b.virtual_address==(uintptr_t)(map.virtual_base+b.physical_address));
 assert(nusantara_os_pmm_free_frames(&pmm)==free0-2u);
 assert(nus_x86_64_dma_sync_ops_init(&sync)==0);
 assert(nus_dma_buffer_sync_for_device(&b,0,b.length,NUS_DMA_TO_DEVICE,&sync,NULL)==0);
 assert(nus_dma_buffer_sync_for_cpu(&b,0,b.length,NUS_DMA_FROM_DEVICE,&sync,NULL)==0);
 nus_dma_buffer_release(nus_x86_64_pmm_dma_release,&a,&b);
 assert(!b.physical_address&&!b.virtual_address&&!b.length);
 assert(nusantara_os_pmm_free_frames(&pmm)==free0&&!a.faulted);
 c.length=4096u;c.alignment=4096u;c.max_physical_address=UINT64_C(0x000FFFFF);
 assert(nus_dma_buffer_acquire(&c,nus_x86_64_pmm_dma_allocate,nus_x86_64_pmm_dma_release,&a,&b)==-4);
 assert(!b.virtual_address&&nusantara_os_pmm_free_frames(&pmm)==free0);
 assert(sync.sync_for_device(NULL,0,1u,1u,NUS_DMA_TO_DEVICE)==-1);
 puts("[LULUS] Phase 648 PMM-backed x86_64 DMA allocator and coherent sync.");return 0;
}
