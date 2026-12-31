/* SPDX-License-Identifier: Apache-2.0 */
#include "native-elf64-pmm-backend.h"
#define PAGE_SIZE UINT64_C(4096)
static int add_u64(uint64_t a,uint64_t b,uint64_t *out){if(b>UINT64_MAX-a)return -1;*out=a+b;return 0;}
static void clear_page(nus_elf64_pmm_page *p){p->virtual_page=0;p->physical_frame=0;p->writable=0;p->executable=0;p->mapped=0;}
static nus_elf64_pmm_page *find_page(nus_elf64_pmm_backend *b,uint64_t va){
 size_t i;uint64_t page=va&~(PAGE_SIZE-1u);
 for(i=0;i<b->page_count;i++)if(b->pages[i].virtual_page==page&&b->pages[i].mapped)return &b->pages[i];
 return 0;
}
static int backend_begin(void *opaque){
 nus_elf64_pmm_backend *b=(nus_elf64_pmm_backend*)opaque;
 if(!b||b->active||b->committed||b->page_count)return -1;
 b->active=1;return 0;
}
static int backend_map(void *opaque,uint64_t address,uint64_t length,uint8_t writable,uint8_t executable){
 nus_elf64_pmm_backend *b=(nus_elf64_pmm_backend*)opaque;
 uint64_t end,first,last,va;
 if(!b||!b->active||writable>1u||executable>1u||(writable&&executable)||!length||add_u64(address,length,&end))return -1;
 first=address&~(PAGE_SIZE-1u);last=(end-1u)&~(PAGE_SIZE-1u);
 for(va=first;;va+=PAGE_SIZE){
  uint64_t frame=0;uint8_t *alias=0;size_t i;
  if(b->page_count>=b->page_capacity)return -1;
  for(i=0;i<b->page_count;i++)if(b->pages[i].virtual_page==va)return -1;
  if(b->allocate_frame(b->frame_context,&frame)!=0||!frame)return -1;
  b->pages[b->page_count].virtual_page=va;b->pages[b->page_count].physical_frame=frame;
  b->pages[b->page_count].writable=writable;b->pages[b->page_count].executable=executable;
  b->pages[b->page_count].mapped=0;b->page_count++;
  if(frame&(PAGE_SIZE-1u))return -1;
  if(b->resolve_frame(b->frame_context,frame,&alias)!=0||!alias)return -1;
  for(i=0;i<(size_t)PAGE_SIZE;i++)alias[i]=0;
  if(nus_x86_64_pt_map_user_page(b->page_tables,b->pml4_physical,va,frame,b->physical_address_bits,writable,executable)!=NUS_X86_64_PT_OK)return -1;
  b->pages[b->page_count-1u].mapped=1;
  if(va==last)break;
  if(va>UINT64_MAX-PAGE_SIZE)return -1;
 }
 return 0;
}
static int transfer(nus_elf64_pmm_backend *b,uint64_t address,const uint8_t *source,size_t length,int zero){
 size_t done=0;
 while(done<length){
  uint64_t current;if(add_u64(address,(uint64_t)done,&current))return -1;
  nus_elf64_pmm_page *p=find_page(b,current);uint8_t *alias;size_t offset=(size_t)(current&(PAGE_SIZE-1u));
  size_t chunk=(size_t)PAGE_SIZE-offset,i;
  if(!p||b->resolve_frame(b->frame_context,p->physical_frame,&alias)!=0||!alias)return -1;
  if(chunk>length-done)chunk=length-done;
  for(i=0;i<chunk;i++)alias[offset+i]=zero?0:source[done+i];
  done+=chunk;
 }
 return 0;
}
static int backend_copy(void *opaque,uint64_t address,const uint8_t *source,size_t length){
 nus_elf64_pmm_backend *b=(nus_elf64_pmm_backend*)opaque;
 if(!b||!b->active||(!source&&length))return -1;
 return transfer(b,address,source,length,0);
}
static int backend_zero(void *opaque,uint64_t address,size_t length){
 nus_elf64_pmm_backend *b=(nus_elf64_pmm_backend*)opaque;
 if(!b||!b->active)return -1;
 return transfer(b,address,0,length,1);
}
static int backend_commit(void *opaque){
 nus_elf64_pmm_backend *b=(nus_elf64_pmm_backend*)opaque;
 if(!b||!b->active)return -1;
 b->active=0;b->committed=1;return 0;
}
static void backend_abort(void *opaque){
 nus_elf64_pmm_backend *b=(nus_elf64_pmm_backend*)opaque;
 if(!b||b->committed)return;
 /* Abort is best-effort and cannot return an error to the loader. Drop the
  * transaction lock even when cleanup stalls so backend_destroy can retry
  * using the ownership metadata retained below. */
 b->active=0;
 while(b->page_count){
  nus_elf64_pmm_page *p=&b->pages[b->page_count-1u];
  if(p->mapped){
   { int r=nus_x86_64_pt_unmap_user_page(b->page_tables,b->pml4_physical,p->virtual_page,p->physical_frame,b->physical_address_bits,p->writable,p->executable); if(r!=NUS_X86_64_PT_OK&&r!=NUS_X86_64_PT_NOT_MAPPED)return; }
   p->mapped=0;
  }
  if(b->release_frame(b->frame_context,p->physical_frame)!=0)return;
  clear_page(p);b->page_count--;
 }
 b->active=0;
}
int nus_elf64_pmm_backend_init(nus_elf64_pmm_backend *b,nus_x86_64_page_table_ops *pt,uint64_t pml4,uint8_t bits,nus_elf64_frame_allocate_fn alloc,nus_elf64_frame_release_fn release,nus_elf64_frame_resolve_fn resolve,void *ctx,nus_elf64_pmm_page *pages,size_t capacity){
 if(!b||!pt||!alloc||!release||!resolve||!pages||!capacity||!pml4||(pml4&(PAGE_SIZE-1u))||bits<12u||bits>52u)return -1;
 b->context=b;b->page_tables=pt;b->pml4_physical=pml4;b->physical_address_bits=bits;b->allocate_frame=alloc;b->release_frame=release;b->resolve_frame=resolve;b->frame_context=ctx;b->pages=pages;b->page_capacity=capacity;b->page_count=0;b->active=0;b->committed=0;return 0;
}
int nus_elf64_pmm_backend_destroy(nus_elf64_pmm_backend *b){
 if(!b||b->active)return -1;
 while(b->page_count){
  nus_elf64_pmm_page *p=&b->pages[b->page_count-1u];
  if(p->mapped){
   { int r=nus_x86_64_pt_unmap_user_page(b->page_tables,b->pml4_physical,p->virtual_page,p->physical_frame,b->physical_address_bits,p->writable,p->executable); if(r!=NUS_X86_64_PT_OK&&r!=NUS_X86_64_PT_NOT_MAPPED)return -1; }
   p->mapped=0;
  }
  if(b->release_frame(b->frame_context,p->physical_frame)!=0)return -1;
  clear_page(p);b->page_count--;
 }
 b->committed=0;return 0;
}
void nus_elf64_pmm_backend_make_ops(nus_elf64_pmm_backend *b,nus_elf64_loader_ops *ops){
 if(!ops)return;
 ops->context=b;ops->begin=backend_begin;ops->map=backend_map;ops->copy=backend_copy;ops->zero=backend_zero;ops->commit=backend_commit;ops->abort=backend_abort;
}
