/* SPDX-License-Identifier: Apache-2.0 */
#include "native-user-stack.h"
static int valid_frame(uint64_t p,uint8_t bits) {
 return p!=0u&&bits>=12u&&bits<=52u&&(p&4095u)==0u&&
  (p&~NUS_X86_64_PTE_ADDRESS_MASK)==0u&&(bits==52u||(p>>bits)==0u);
}
static int canonical_user(uint64_t a) {
 return a!=0u && a<UINT64_C(0x0000800000000000);
}
static int range_valid(uint64_t base,size_t pages) {
 uint64_t bytes,end;
 if(pages==0u||pages>(size_t)(UINT64_MAX/4096u)||(base&4095u)!=0u||
  base<UINT64_C(0x10000)+4096u)return 0;
 bytes=(uint64_t)pages*4096u;
 if(base>UINT64_MAX-bytes)return 0;
 end=base+bytes;
 if(end>UINT64_C(0x0000800000000000)-4096u)return 0;
 return canonical_user(base-4096u)&&canonical_user(base)&&canonical_user(end)&&canonical_user(end+4096u);
}
int nus_x86_64_native_user_stack_init(nus_x86_64_native_user_stack *s,
 nusantara_os_physical_frame_allocator_t *pmm,const nus_x86_64_page_table_ops *pt,
 uint64_t root,uint8_t bits,nus_x86_64_user_stack_zero_frame_fn zero,void *zc,
 uint64_t *frames,uint8_t *mapped,size_t cap) {
 size_t i;
 if(s==0||pmm==0||pmm->initialized==0u||pt==0||pt->table_pointer==0||
  pt->allocate_table==0||pt->release_table==0||pt->invalidate_page_sync==0||
  root==0u||(root&4095u)!=0u||bits<12u||bits>52u||zero==0||
  frames==0||mapped==0||cap==0u||cap>SIZE_MAX/sizeof(*frames)||
  ((pt->acquire_mutation_guard==0)!=(pt->release_mutation_guard==0)))
  return -1;
 if(s->initialized!=0u&&s->page_count!=0u)return -1;
 s->pmm=pmm;s->page_table=pt;s->zero_frame=zero;s->zero_context=zc;
 s->pml4_physical=root;s->stack_base=0u;s->stack_top=0u;
 s->frames=frames;s->mapped=mapped;s->capacity=cap;s->page_count=0u;
 s->physical_address_bits=bits;s->initialized=1u;s->active=0u;
 for(i=0u;i<cap;i++){frames[i]=0u;mapped[i]=0u;}
 return 0;
}
int nus_x86_64_native_user_stack_create(nus_x86_64_native_user_stack *s,
 uint64_t base,size_t pages) {
 size_t i;
 int status;
 if(s==0||s->initialized==0u)return -1;
 if(s->active!=0u||s->page_count!=0u||!range_valid(base,pages)||pages>s->capacity)return -1;
 status=nus_x86_64_pt_check_page_unmapped(s->page_table,s->pml4_physical,base-4096u,s->physical_address_bits);
 if(status!=NUS_X86_64_PT_OK)return -1;
 status=nus_x86_64_pt_check_page_unmapped(s->page_table,s->pml4_physical,base+(uint64_t)pages*4096u,s->physical_address_bits);
 if(status!=NUS_X86_64_PT_OK)return -1;
 for(i=0u;i<pages;i++)
  if(nus_x86_64_pt_check_page_unmapped(s->page_table,s->pml4_physical,base+(uint64_t)i*4096u,s->physical_address_bits)!=NUS_X86_64_PT_OK)return -1;
 s->stack_base=base;s->stack_top=base+(uint64_t)pages*4096u;
 for(i=0u;i<pages;i++) {
  uint64_t frame=0u,va=base+(uint64_t)i*4096u;
  if(nusantara_os_pmm_allocate(s->pmm,&frame)!=NUSANTARA_OS_PMM_OK)goto rollback;
  s->frames[i]=frame;s->mapped[i]=0u;s->page_count=i+1u;
  if(!valid_frame(frame,s->physical_address_bits)||s->zero_frame(s->zero_context,frame)!=0||
   nus_x86_64_pt_map_user_page(s->page_table,s->pml4_physical,va,frame,
    s->physical_address_bits,1u,0u)!=NUS_X86_64_PT_OK)goto rollback;
  s->mapped[i]=1u;
 }
 s->active=1u;return 0;
rollback:
 (void)nus_x86_64_native_user_stack_destroy(s);
 return -1;
}
int nus_x86_64_native_user_stack_destroy(nus_x86_64_native_user_stack *s) {
 int failed=0;
 if(s==0||s->initialized==0u)return -1;
 while(s->page_count!=0u) {
  size_t i=s->page_count-1u;uint64_t frame=s->frames[i];
  uint64_t va=s->stack_base+(uint64_t)i*4096u;
  if(s->mapped[i]!=0u) {
   int r=nus_x86_64_pt_unmap_user_page(s->page_table,s->pml4_physical,
    va,frame,s->physical_address_bits,1u,0u);
   if(r!=NUS_X86_64_PT_OK&&r!=NUS_X86_64_PT_NOT_MAPPED){failed=1;break;}
   s->mapped[i]=0u;
  }
  if(nusantara_os_pmm_free(s->pmm,frame)!=NUSANTARA_OS_PMM_OK){failed=1;break;}
  s->frames[i]=0u;s->mapped[i]=0u;--s->page_count;
 }
 if(failed)return -1;
 s->active=0u;s->stack_base=0u;s->stack_top=0u;return 0;
}
