#include "dma-sync-native.h"
#include <stddef.h>
#include <stdint.h>
#if !defined(__x86_64__)
#error "Native x86_64 DMA synchronization requires x86_64"
#endif
static int valid(uint64_t p,uintptr_t v,uint32_t n,nus_dma_direction d){
 if(!p||!v||!n||(d!=NUS_DMA_TO_DEVICE&&d!=NUS_DMA_FROM_DEVICE&&d!=NUS_DMA_BIDIRECTIONAL))return 0;
 if ((uint64_t)(n - 1u) > UINT64_MAX - p ||
     (uintptr_t)(n - 1u) > UINTPTR_MAX - v) return 0;
 return 1;
}
static int sync_dev(void *c,uint64_t p,uintptr_t v,uint32_t n,nus_dma_direction d){(void)c;if(!valid(p,v,n,d))return -1;__asm__ __volatile__("mfence":::"memory");return 0;}
static int sync_cpu(void *c,uint64_t p,uintptr_t v,uint32_t n,nus_dma_direction d){(void)c;if(!valid(p,v,n,d))return -1;__asm__ __volatile__("mfence":::"memory");return 0;}
int nus_x86_64_dma_sync_ops_init(nus_dma_sync_ops *o){if(!o)return -1;o->sync_for_device=sync_dev;o->sync_for_cpu=sync_cpu;return 0;}
