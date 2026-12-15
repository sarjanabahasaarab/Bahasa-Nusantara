/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "page-table-pool.h"
_Alignas(4096) static uint8_t pages[4u*4096u];
int main(void)
{
 nusantara_arm64_page_table_pool_t pool;
 nusantara_arm64_mmu_t mmu;
 nusantara_arm64_page_table_t extra={0,0u};
 unsigned i;
 for(i=0u;i<sizeof(pages);++i)pages[i]=0xa5u;
 assert(nusantara_arm64_page_table_pool_init(&pool,pages,
   UINT64_C(0x41000000),4u)==NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
 assert(nusantara_arm64_page_table_pool_init_mmu(&pool,&mmu)==
   NUSANTARA_ARM64_PAGE_TABLE_POOL_OK);
 assert(pool.pages_used==1u);
 assert(mmu.root.physical_address==UINT64_C(0x41000000));
 for(i=0u;i<NUSANTARA_ARM64_TABLE_ENTRIES;++i)assert(mmu.root.entries[i]==0u);
 assert(nusantara_arm64_mmu_map_page(&mmu,UINT64_C(0x40080000),
   UINT64_C(0x40080000),NUSANTARA_ARM64_PAGE_KERNEL_RW,1)==NUSANTARA_ARM64_MMU_OK);
 assert(pool.pages_used==4u);
 assert(nusantara_arm64_mmu_map_page(&mmu,UINT64_C(0x40081000),
   UINT64_C(0x40081000),NUSANTARA_ARM64_PAGE_KERNEL_RW,1)==NUSANTARA_ARM64_MMU_OK);
 assert(pool.pages_used==4u);
 assert(nusantara_arm64_mmu_lookup_page(&mmu,UINT64_C(0x40080000))!=0u);
 assert(nusantara_arm64_mmu_lookup_page(&mmu,UINT64_C(0x40081000))!=0u);
 assert(!nusantara_arm64_page_table_pool_allocate(&pool,&extra));
 assert(extra.entries==0&&extra.physical_address==0u);
 assert(pool.pages_used==4u);
 assert(nusantara_arm64_page_table_pool_init(&pool,pages+1,
   UINT64_C(0x41000000),2u)==NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_RANGE);
 assert(!pool.initialized);
 assert(nusantara_arm64_page_table_pool_init(&pool,pages,
   UINT64_C(0xfffffff000),2u)==NUSANTARA_ARM64_PAGE_TABLE_POOL_INVALID_RANGE);
 assert(!pool.initialized);
 return 0;
}
