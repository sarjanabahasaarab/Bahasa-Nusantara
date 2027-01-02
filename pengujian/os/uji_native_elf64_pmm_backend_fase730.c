/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-elf64-pmm-backend.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {
 uint64_t root[512], tables[8][512]; uint8_t table_used[8];
 uint8_t data[8][4096]; uint8_t data_used[8]; unsigned invalidations;
 unsigned resolve_calls, fail_resolve_call; uint8_t fail_free_once;
} fixture;
static int table_ptr(void *c,uint64_t p,uint64_t **out){
 fixture*f=c;unsigned i;if(p==0x1000){*out=f->root;return 0;}
 for(i=0;i<8;i++) {
  if(f->table_used[i]&&p==UINT64_C(0x2000)+(uint64_t)i*4096u) {
   *out=f->tables[i];
   return 0;
  }
 }
 return -1;
}
static int table_alloc(void*c,uint64_t*p,uint64_t**out){
 fixture*f=c;unsigned i;for(i=0;i<8;i++)if(!f->table_used[i]){f->table_used[i]=1;memset(f->tables[i],0,4096);*p=0x2000u+(uint64_t)i*4096u;*out=f->tables[i];return 0;}return -1;
}
static int table_free(void*c,uint64_t p){fixture*f=c;unsigned i;for(i=0;i<8;i++)if(p==0x2000u+(uint64_t)i*4096u&&f->table_used[i]){f->table_used[i]=0;return 0;}return -1;}
static int invalidate(void*c,uint64_t va){fixture*f=c;(void)va;f->invalidations++;return 0;}
static int frame_alloc(void*c,uint64_t*p){fixture*f=c;unsigned i;for(i=0;i<8;i++)if(!f->data_used[i]){f->data_used[i]=1;memset(f->data[i],0,4096);*p=0x100000u+(uint64_t)i*4096u;return 0;}return -1;}
static int frame_free(void*c,uint64_t p){fixture*f=c;unsigned i;if(f->fail_free_once){f->fail_free_once=0;return -1;}for(i=0;i<8;i++)if(p==0x100000u+(uint64_t)i*4096u&&f->data_used[i]){f->data_used[i]=0;return 0;}return -1;}
static int frame_resolve(void*c,uint64_t p,uint8_t**out){fixture*f=c;unsigned i;f->resolve_calls++;if(f->fail_resolve_call&&f->resolve_calls==f->fail_resolve_call)return -1;for(i=0;i<8;i++)if(p==0x100000u+(uint64_t)i*4096u&&f->data_used[i]){*out=f->data[i];return 0;}return -1;}
static void w16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void w32(uint8_t*p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void w64(uint8_t*p,uint64_t v){unsigned i;for(i=0;i<8;i++)p[i]=(uint8_t)(v>>(8*i));}
static void make_elf(uint8_t*b){
 memset(b,0,256);b[0]=0x7f;b[1]='E';b[2]='L';b[3]='F';b[4]=2;b[5]=1;b[6]=1;
 w16(b+16,2);w16(b+18,62);w32(b+20,1);w64(b+24,0x400000);w64(b+32,64);
 w16(b+52,64);w16(b+54,56);w16(b+56,1);w32(b+64,1);w32(b+68,5);
 w64(b+72,120);w64(b+80,0x400000);w64(b+96,4);w64(b+104,16);w64(b+112,1);
 memcpy(b+120,"CODE",4);
}
int main(void){
 fixture f={0};nus_x86_64_page_table_ops pt={0};nus_elf64_pmm_backend backend={0};
 nus_elf64_pmm_page pages[NUS_ELF64_PMM_MAX_PAGES];nus_elf64_loader_ops ops;
 uint8_t elf[256];uint64_t entry=0;uint64_t *root;
 pt.context=&f;pt.table_pointer=table_ptr;pt.allocate_table=table_alloc;pt.release_table=table_free;
 pt.invalidate_page_sync=invalidate;
 assert(table_ptr(&f,0x1000,&root)==0&&root==f.root);
 assert(nus_elf64_pmm_backend_init(&backend,&pt,0x1000,48,frame_alloc,frame_free,frame_resolve,&f,pages,NUS_ELF64_PMM_MAX_PAGES)==0);
 nus_elf64_pmm_backend_make_ops(&backend,&ops);make_elf(elf);
 assert(nus_elf64_load_user_image(elf,sizeof elf,&ops,&entry)==NUS_ELF64_LOAD_OK);
 assert(entry==0x400000&&backend.committed&&backend.page_count==1);
 assert(f.data_used[0]&&memcmp(f.data[0],"CODE",4)==0);
 for(unsigned i=4;i<16;i++)assert(f.data[0][i]==0);
 {
  uint64_t e1=f.root[(UINT64_C(0x400000)>>39)&511u];uint64_t e2,e3,leaf;
  uint64_t *pdpt=0,*pd=0,*ptab=0;
  assert((e1&NUS_X86_64_PTE_USER)!=0u);assert(table_ptr(&f,e1&NUS_X86_64_PTE_ADDRESS_MASK,&pdpt)==0);
  e2=pdpt[(UINT64_C(0x400000)>>30)&511u];assert((e2&NUS_X86_64_PTE_USER)!=0u);assert(table_ptr(&f,e2&NUS_X86_64_PTE_ADDRESS_MASK,&pd)==0);
  e3=pd[(UINT64_C(0x400000)>>21)&511u];assert((e3&NUS_X86_64_PTE_USER)!=0u);assert(table_ptr(&f,e3&NUS_X86_64_PTE_ADDRESS_MASK,&ptab)==0);
  leaf=ptab[(UINT64_C(0x400000)>>12)&511u];assert((leaf&NUS_X86_64_PTE_USER)!=0u);
  assert((leaf&NUS_X86_64_PTE_WRITABLE)==0u);assert((leaf&NUS_X86_64_PTE_NO_EXECUTE)==0u);
 }
 assert(nus_elf64_pmm_backend_destroy(&backend)==0);
 assert(backend.page_count==0&&!backend.committed);
 for(unsigned i=0;i<8;i++)assert(!f.data_used[i]&&!f.table_used[i]);
 /* Force copy failure after mapping, then force the first abort-time frame
  * release to fail. The abort must unlock the backend and retain ownership
  * metadata so an explicit destroy retry can finish cleanup safely. */
 f.fail_resolve_call=f.resolve_calls+2u;
 f.fail_free_once=1u;
 assert(nus_elf64_load_user_image(elf,sizeof elf,&ops,&entry)==NUS_ELF64_LOAD_BACKEND);
 assert(!backend.active&&backend.page_count==1u&&!backend.committed);
 assert(f.data_used[0]);
 assert(nus_elf64_pmm_backend_destroy(&backend)==0);
 assert(backend.page_count==0u&&!backend.active&&!backend.committed);
 for(unsigned i=0;i<8;i++)assert(!f.data_used[i]&&!f.table_used[i]);
 puts("[LULUS] Phase 731: abort releases transaction lock on cleanup failure; retained frame ownership is safely reclaimed by destroy retry.");
 return 0;
}
