/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_PAGE_TABLE_POOL_H
#define NUSANTARA_ARM64_PAGE_TABLE_POOL_H
#include <stddef.h>
#include <stdint.h>
#include "mmu.h"
typedef enum nusantara_arm64_page_table_pool_status {
 NUSANTARA_ARM64_PAGE_TABLE_POOL_OK=0,
 NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_ARGUMENT,
 NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_RANGE,
 NUSANTARA_ARM64_PAGE_TABLE_POOL_EXHAUSTED
} nusantara_arm64_page_table_pool_status_t;
typedef struct nusantara_arm64_page_table_pool {
 uint8_t *storage;
 uint64_t physical_base;
 size_t page_capacity;
 size_t pages_used;
 int initialized;
} nusantara_arm64_page_table_pool_t;
/* Storage and its physical range must be reserved from PMM before use.
 * The pool is caller-owned, contiguous, writable RAM; this API does not
 * allocate physical frames or assume a physical-to-virtual direct map. */
nusantara_arm64_page_table_pool_status_t
nusantara_arm64_page_table_pool_init(nusantara_arm64_page_table_pool_t *pool,
 void *storage,uint64_t physical_base,size_t page_capacity);
int nusantara_arm64_page_table_pool_allocate(void *context,
 nusantara_arm64_page_table_t *table);
nusantara_arm64_page_table_pool_status_t
nusantara_arm64_page_table_pool_init_mmu(nusantara_arm64_page_table_pool_t *pool,
 nusantara_arm64_mmu_t *mmu,
 nusantara_arm64_page_table_allocate_fn fallback,void *fallback_context);
#endif
