#ifndef NUSANTARA_X86_64_DMA_SYNC_NATIVE_H
#define NUSANTARA_X86_64_DMA_SYNC_NATIVE_H
#include "dma-sync.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Coherent x86_64 DMA ownership fences; not suitable for non-coherent buses. */
int nus_x86_64_dma_sync_ops_init(nus_dma_sync_ops *ops);
#ifdef __cplusplus
}
#endif
#endif
