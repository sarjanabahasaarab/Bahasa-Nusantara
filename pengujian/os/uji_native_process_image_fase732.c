/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-process-image.h"
#include "../../src/runtime/os/arch/x86_64/native-user-entry.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint64_t root[512],tables[8][512];uint8_t used[8];uint8_t frames[4][4096];uint8_t frame_used[4];uint8_t pmm_frames[4][4096];uint8_t user_stack[8192];int user_write_fail;int resolve_fail_once;int release_fail_once;} fixture;
static int table_ptr(void*c,uint64_t p,uint64_t**out){fixture*f=c;unsigned i;if(p==0x1000){*out=f->root;return 0;}for(i=0;i<8;i++)if(f->used[i]&&p==0x2000u+(uint64_t)i*4096u){*out=f->tables[i];return 0;}return -1;}
static int table_alloc(void*c,uint64_t*p,uint64_t**out){fixture*f=c;unsigned i;for(i=0;i<8;i++)if(!f->used[i]){f->used[i]=1;memset(f->tables[i],0,4096);*p=0x2000u+(uint64_t)i*4096u;*out=f->tables[i];return 0;}return -1;}
static int table_free(void*c,uint64_t p){fixture*f=c;unsigned i;for(i=0;i<8;i++)if(f->used[i]&&p==0x2000u+(uint64_t)i*4096u){f->used[i]=0;return 0;}return -1;}
static int invalidate(void*c,uint64_t a){(void)c;(void)a;return 0;}
static int write_user(void*c,uint64_t a,const void*src,uint64_t n){fixture*f=c;if(f->user_write_fail||a<0x70000000u||n>sizeof f->user_stack||a-0x70000000u>sizeof f->user_stack-n)return -1;memcpy(f->user_stack+(size_t)(a-0x70000000u),src,(size_t)n);return 0;}
static int frame_alloc(void*c,uint64_t*p){fixture*f=c;unsigned i;for(i=0;i<4;i++)if(!f->frame_used[i]){f->frame_used[i]=1;*p=0x100000u+(uint64_t)i*4096u;return 0;}return -1;}
static int frame_free(void*c,uint64_t p){fixture*f=c;unsigned i;if(f->release_fail_once){f->release_fail_once=0;return -1;}for(i=0;i<4;i++)if(f->frame_used[i]&&p==0x100000u+(uint64_t)i*4096u){f->frame_used[i]=0;return 0;}return -1;}
static int frame_resolve(void*c,uint64_t p,uint8_t**out){fixture*f=c;unsigned i;if(f->resolve_fail_once){f->resolve_fail_once=0;return -1;}for(i=0;i<4;i++)if(f->frame_used[i]&&p==0x100000u+(uint64_t)i*4096u){*out=f->frames[i];return 0;}return -1;}
static int zero_frame(void*c,uint64_t p){fixture*f=c;unsigned i;if(p<0x200000u)return -1;i=(unsigned)((p-0x200000u)/4096u);if(i>=4u)return -1;memset(f->pmm_frames[i],0,4096);return 0;}
static void w16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void w32(uint8_t*p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void w64(uint8_t*p,uint64_t v){unsigned i;for(i=0;i<8;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint8_t seed[1024];static size_t seed_size;
static void append_seed(const char *name,uint32_t mode,const uint8_t *data,uint32_t size,uint32_t ino,uint32_t links){char h[111];uint32_t v[13]={ino,mode,0u,0u,links,0u,size,0u,0u,0u,0u,(uint32_t)strlen(name)+1u,0u};int n=snprintf(h,sizeof h,"070701%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x",v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12]);assert(n==110);memcpy(seed+seed_size,h,110u);seed_size+=110u;memcpy(seed+seed_size,name,strlen(name)+1u);seed_size+=strlen(name)+1u;while(seed_size&3u)seed[seed_size++]=0u;if(size){memcpy(seed+seed_size,data,size);seed_size+=size;}while(seed_size&3u)seed[seed_size++]=0u;}
static void make_seed(const uint8_t *elf,size_t size,uint32_t mode){seed_size=0u;memset(seed,0,sizeof seed);append_seed("init",mode,elf,(uint32_t)size,1u,1u);append_seed("TRAILER!!!",0u,0,0u,2u,1u);}
static void make_elf(uint8_t*b){memset(b,0,256);b[0]=0x7f;b[1]='E';b[2]='L';b[3]='F';b[4]=2;b[5]=1;b[6]=1;w16(b+16,2);w16(b+18,62);w32(b+20,1);w64(b+24,0x400000);w64(b+32,64);w16(b+52,64);w16(b+54,56);w16(b+56,1);w32(b+64,1);w32(b+68,5);w64(b+72,120);w64(b+80,0x400000);w64(b+96,4);w64(b+104,16);w64(b+112,1);memcpy(b+120,"CODE",4);}
int main(void){
 fixture f={0};nus_x86_64_page_table_ops pt={0};nusantara_os_physical_frame_allocator_t pmm={0};
 nusantara_os_memory_extent_t extent={0x200000u,0x4000u};uint8_t bitmap[1]={0};
 nus_elf64_pmm_backend elf={0};nus_elf64_pmm_page elf_pages[NUS_ELF64_PMM_MAX_PAGES];
 nus_x86_64_native_user_stack stack={0};uint64_t stack_frames[2];uint8_t stack_mapped[2];
 nus_x86_64_native_process_image process={0};uint8_t invalid_elf[64]={0},valid_elf[256],scratch[256];
 assert(nusantara_os_pmm_init(&pmm,&extent,1,bitmap,sizeof bitmap)==NUSANTARA_OS_PMM_OK);
 pt.context=&f;pt.table_pointer=table_ptr;pt.allocate_table=table_alloc;pt.release_table=table_free;pt.invalidate_page_sync=invalidate;
 assert(nus_elf64_pmm_backend_init(&elf,&pt,0x1000,48,frame_alloc,frame_free,frame_resolve,&f,elf_pages,NUS_ELF64_PMM_MAX_PAGES)==0);
 assert(nus_x86_64_native_user_stack_init(&stack,&pmm,&pt,0x1000,48,zero_frame,&f,stack_frames,stack_mapped,2)==0);
 assert(nus_x86_64_process_image_init(&process,&elf,&stack)==NUS_X86_64_PROCESS_IMAGE_OK);
 assert(nus_x86_64_process_image_create(&process,invalid_elf,sizeof invalid_elf,0x70000000u,2)==NUS_X86_64_PROCESS_IMAGE_ELF_FAILURE);
 assert(!process.loaded&&elf.page_count==0&&!stack.active&&stack.page_count==0);
 make_elf(valid_elf);
 /* A failed ELF backend transaction may leave ownership metadata when its
  * first release attempt fails. The process-image layer must retry cleanup
  * and leave the backend reusable rather than strand the allocated frame. */
 f.resolve_fail_once=1;f.release_fail_once=1;
 assert(nus_x86_64_process_image_create(&process,valid_elf,sizeof valid_elf,0x70000000u,2)==NUS_X86_64_PROCESS_IMAGE_ELF_FAILURE);
 assert(!process.loaded&&elf.page_count==0u&&!elf.active&&!elf.committed);
 for(unsigned i=0;i<4;i++)assert(!f.frame_used[i]);
 /* If begin rejects a stale active flag, retry the backend abort hook before
  * returning so the process image is not left permanently un-recoverable. */
 {
  uint64_t stale_frame=0u;
  assert(frame_alloc(&f,&stale_frame)==0);
  elf_pages[0]=(nus_elf64_pmm_page){0x500000u,stale_frame,0u,0u,0u};
  elf.page_count=1u;elf.active=1u;
  assert(nus_x86_64_process_image_create(&process,valid_elf,sizeof valid_elf,0x70000000u,2)==NUS_X86_64_PROCESS_IMAGE_ELF_FAILURE);
  assert(!elf.active&&!elf.page_count&&!elf.committed);
  assert(!f.frame_used[0]&&!f.frame_used[1]&&!f.frame_used[2]&&!f.frame_used[3]);
 }
 make_seed(valid_elf,sizeof valid_elf,0100644u);
 assert(nus_initramfs_rofs_mount(seed,seed_size)==NUS_INITRAMFS_ROFS_OK);
 assert(nus_x86_64_process_image_create_from_initramfs(&process,"/init",scratch,sizeof scratch,0x70000000u,2,write_user,&f)==NUS_X86_64_PROCESS_IMAGE_INITRAMFS_FAILURE);
 assert(!process.loaded&&elf.page_count==0u&&!stack.active);
 make_seed(valid_elf,sizeof valid_elf,0100755u);
 assert(nus_initramfs_rofs_mount(seed,seed_size)==NUS_INITRAMFS_ROFS_OK);
 assert(nus_x86_64_process_image_create_from_initramfs(&process,"/missing",scratch,sizeof scratch,0x70000000u,2,write_user,&f)==NUS_X86_64_PROCESS_IMAGE_INITRAMFS_FAILURE);
 assert(nus_x86_64_process_image_create_from_initramfs(&process,"/init",scratch,128u,0x70000000u,2,write_user,&f)==NUS_X86_64_PROCESS_IMAGE_INITRAMFS_FAILURE);
 assert(nus_x86_64_process_image_create_from_initramfs(&process,"/init",scratch,sizeof scratch,0x70000000u,2,write_user,&f)==NUS_X86_64_PROCESS_IMAGE_OK);
 assert(memcmp(scratch,valid_elf,sizeof valid_elf)==0);
 assert(process.loaded&&process.entry_point==0x400000u&&process.user_stack_top==0x70002000u);
 assert(process.stack_abi.ready&&process.stack_abi.stack_pointer==0x70001fd0u);
 {nus_x86_64_user_entry_context entry={0};
  assert(nus_x86_64_user_entry_prepare_sysv(&process,&process.stack_abi,&entry)==0);
  assert(entry.ready_for_iret&&entry.sysv_process_stack);
  assert(entry.iret.rip==0x400000u&&entry.iret.cs==NUS_X86_64_USER_CODE_SELECTOR);
  assert(entry.iret.rflags==NUS_X86_64_USER_INITIAL_RFLAGS);
  assert(entry.iret.rsp==process.stack_abi.stack_pointer&&entry.iret.ss==NUS_X86_64_USER_DATA_SELECTOR);
  assert(entry.initial_return_slot==0u&&entry.initial_return_value==0u);
 }
 {uint64_t words[6];memcpy(words,f.user_stack+sizeof f.user_stack-48u,sizeof words);assert(words[0]==0u&&words[1]==0u&&words[2]==0u&&words[3]==NUS_X86_64_SYSV_AT_NULL&&words[4]==0u&&words[5]==0u);}
 assert(elf.committed&&elf.page_count==1u&&stack.active&&stack.page_count==2u);
 assert(nusantara_os_pmm_free_frames(&pmm)==2u);
 assert(nus_x86_64_process_image_destroy(&process)==NUS_X86_64_PROCESS_IMAGE_OK);
 assert(!process.initialized&&nusantara_os_pmm_free_frames(&pmm)==4u);
 assert(nus_x86_64_process_image_init(&process,&elf,&stack)==NUS_X86_64_PROCESS_IMAGE_OK);
 f.user_write_fail=1;
 assert(nus_x86_64_process_image_create_from_initramfs(&process,"/init",scratch,sizeof scratch,0x70000000u,2,write_user,&f)==NUS_X86_64_PROCESS_IMAGE_STACK_ABI_FAILURE);
 assert(!process.initialized&&!stack.active&&stack.page_count==0u&&elf.page_count==0u);
 assert(nusantara_os_pmm_free_frames(&pmm)==4u);
 for(unsigned i=0;i<4;i++)assert(!f.frame_used[i]);
 for(unsigned i=0;i<8;i++)assert(!f.used[i]);
 return 0;
}
