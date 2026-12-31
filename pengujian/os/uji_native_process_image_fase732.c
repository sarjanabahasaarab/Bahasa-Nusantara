/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-process-image.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef struct {uint64_t root[512],tables[4][512];uint8_t used[4];uint8_t frames[4][4096];uint8_t frame_used[4];} fixture;
static int table_ptr(void*c,uint64_t p,uint64_t**out){fixture*f=c;unsigned i;if(p==0x1000){*out=f->root;return 0;}for(i=0;i<4;i++)if(f->used[i]&&p==0x2000u+(uint64_t)i*4096u){*out=f->tables[i];return 0;}return -1;}
static int table_alloc(void*c,uint64_t*p,uint64_t**out){fixture*f=c;unsigned i;for(i=0;i<4;i++)if(!f->used[i]){f->used[i]=1;memset(f->tables[i],0,4096);*p=0x2000u+(uint64_t)i*4096u;*out=f->tables[i];return 0;}return -1;}
static int table_free(void*c,uint64_t p){fixture*f=c;unsigned i;for(i=0;i<4;i++)if(f->used[i]&&p==0x2000u+(uint64_t)i*4096u){f->used[i]=0;return 0;}return -1;}
static int invalidate(void*c,uint64_t a){(void)c;(void)a;return 0;}
static int frame_alloc(void*c,uint64_t*p){fixture*f=c;unsigned i;for(i=0;i<4;i++)if(!f->frame_used[i]){f->frame_used[i]=1;*p=0x100000u+(uint64_t)i*4096u;return 0;}return -1;}
static int frame_free(void*c,uint64_t p){fixture*f=c;unsigned i;for(i=0;i<4;i++)if(f->frame_used[i]&&p==0x100000u+(uint64_t)i*4096u){f->frame_used[i]=0;return 0;}return -1;}
static int frame_resolve(void*c,uint64_t p,uint8_t**out){fixture*f=c;unsigned i;for(i=0;i<4;i++)if(f->frame_used[i]&&p==0x100000u+(uint64_t)i*4096u){*out=f->frames[i];return 0;}return -1;}
static int zero_frame(void*c,uint64_t p){uint8_t*alias=0;if(frame_resolve(c,p,&alias))return -1;memset(alias,0,4096);return 0;}
int main(void){
 fixture f={0};nus_x86_64_page_table_ops pt={0};nusantara_os_physical_frame_allocator_t pmm={0};
 nusantara_os_memory_extent_t extent={0x200000u,0x4000u};uint8_t bitmap[1]={0};
 nus_elf64_pmm_backend elf={0};nus_elf64_pmm_page elf_pages[NUS_ELF64_PMM_MAX_PAGES];
 nus_x86_64_native_user_stack stack={0};uint64_t stack_frames[2];uint8_t stack_mapped[2];
 nus_x86_64_native_process_image process={0};uint8_t invalid_elf[64]={0};
 assert(nusantara_os_pmm_init(&pmm,&extent,1,bitmap,sizeof bitmap)==NUSANTARA_OS_PMM_OK);
 pt.context=&f;pt.table_pointer=table_ptr;pt.allocate_table=table_alloc;pt.release_table=table_free;pt.invalidate_page_sync=invalidate;
 assert(nus_elf64_pmm_backend_init(&elf,&pt,0x1000,48,frame_alloc,frame_free,frame_resolve,&f,elf_pages,NUS_ELF64_PMM_MAX_PAGES)==0);
 assert(nus_x86_64_native_user_stack_init(&stack,&pmm,&pt,0x1000,48,zero_frame,&f,stack_frames,stack_mapped,2)==0);
 assert(nus_x86_64_process_image_init(&process,&elf,&stack)==NUS_X86_64_PROCESS_IMAGE_OK);
 assert(nus_x86_64_process_image_create(&process,invalid_elf,sizeof invalid_elf,0x70000000u,2)==NUS_X86_64_PROCESS_IMAGE_ELF_FAILURE);
 assert(!process.loaded&&elf.page_count==0&&!stack.active&&stack.page_count==0);
 assert(nus_x86_64_process_image_destroy(&process)==NUS_X86_64_PROCESS_IMAGE_OK);
 assert(!process.initialized&&nusantara_os_pmm_free_frames(&pmm)==4u);
 return 0;
}
