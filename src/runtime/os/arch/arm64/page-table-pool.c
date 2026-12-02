/* SPDX-License-Identifier: Apache-2.0 */
#include "page-table-pool.h"
#include <stdint.h>
static int valid_physical_range(uint64_t base,size_t pages)
{
 uint64_t bytes;
 if(pages==0u||pages>(size_t)(UINT64_MAX/NUSANTARA_ARM64_PAGE_SIZE))return 0;
 bytes=(uint64_t)pages*NUSANTARA_ARM64_PAGE_SIZE;
 return (base&(NUSANTARA_ARM64_PAGE_SIZE-1u))==0u&&
        base<NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT&&
        bytes<=NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT-base;
}
nusantara_arm64_page_table_pool_status_t
nusantara_arm64_page_table_pool_init(nusantara_arm64_page_table_pool_t *pool,
 void *storage,uint64_t physical_base,size_t page_capacity)
{
 if(pool!=0){pool->storage=0;pool->physical_base=0u;pool->page_capacity=0u;
  pool->pages_used=0u;pool->initialized=0;}
 if(pool==0||storage==0)return NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_ARGUMENT;
 if(((uintptr_t)storage&(NUSANTARA_ARM64_PAGE_SIZE-1u))!=0u||
    !valid_physical_range(physical_base,page_capacity))
  return NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_RANGE;
 pool->storage=(uint8_t *)storage;pool->physical_base=physical_base;
 pool->page_capacity=page_capacity;pool->pages_used=0u;pool->initialized=1;
 return NUSANTARA_ARM64_PAGE_TABLE_POOL_OK;
}
int nusantara_arm64_page_table_pool_allocate(void *context,
 nusantara_arm64_page_table_t *table)
{
 nusantara_arm64_page_table_pool_t *pool=(nusantara_arm64_page_table_pool_t *)context;
 size_t index;
 if(table!=0){table->entries=0;table->physical_address=0u;}
 if(pool==0||table==0||!pool->initialized||pool->storage==0||
    pool->pages_used>=pool->page_capacity)return 0;
 index=pool->pages_used++;
 table->entries=(uint64_t *)(void *)(pool->storage+
    index*NUSANTARA_ARM64_PAGE_SIZE);
 table->physical_address=pool->physical_base+
    (uint64_t)index*NUSANTARA_ARM64_PAGE_SIZE;
 {
  size_t i;
  for(i=0u;i<NUSANTARA_ARM64_TABLE_ENTRIES;++i)table->entries[i]=0u;
 }
 return 1;
}
nusantara_arm64_page_table_pool_status_t
nusantara_arm64_page_table_pool_init_mmu(nusantara_arm64_page_table_pool_t *pool,
 nusantara_arm64_mmu_t *mmu,
 nusantara_arm64_page_table_allocate_fn fallback,void *fallback_context)
{
 nusantara_arm64_page_table_t root;
 (void)fallback;(void)fallback_context;
 if(pool==0||mmu==0||!pool->initialized)return NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_ARGUMENT;
 if(!nusantara_arm64_page_table_pool_allocate(pool,&root))
  return NUSANTARA_ARM64_PAGE_TABLE_POOL_EXHAUSTED;
 if(!nusantara_arm64_mmu_init(mmu,root.entries,root.physical_address,
       nusantara_arm64_page_table_pool_allocate,pool))
  return NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_RANGE;
 return NUSANTARA_ARM64_PAGE_TABLE_POOL_OK;
}
