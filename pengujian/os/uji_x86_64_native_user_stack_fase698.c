#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/arch/x86_64/native-user-stack.h"
typedef struct fixture {uint64_t root[512],tables[5][512];uint8_t used[5];unsigned zeroed,invalidated;} fixture;
static int ptr(void*c,uint64_t p,uint64_t**e){fixture*f=c;unsigned i;if(p==0x1000){*e=f->root;return 0;}for(i=0;i<5;i++)if(p==0x2000u+(uint64_t)i*4096u&&f->used[i]){*e=f->tables[i];return 0;}return -1;}
static int alloc(void*c,uint64_t*p,uint64_t**e){fixture*f=c;unsigned i;for(i=0;i<5;i++)if(!f->used[i]){f->used[i]=1;memset(f->tables[i],0,sizeof(f->tables[i]));*p=0x2000u+(uint64_t)i*4096u;*e=f->tables[i];return 0;}return -1;}
static int release(void*c,uint64_t p){fixture*f=c;unsigned i;for(i=0;i<5;i++)if(p==0x2000u+(uint64_t)i*4096u&&f->used[i]){f->used[i]=0;return 0;}return -1;}
static int inv(void*c,uint64_t a){fixture*f=c;(void)a;f->invalidated++;return 0;}
static int zero(void*c,uint64_t p){fixture*f=c;assert(p>=0x100000u);f->zeroed++;return 0;}
static uint64_t *leaf(fixture*f,uint64_t va){uint64_t *t=f->root;unsigned ix[4]={(va>>39)&511u,(va>>30)&511u,(va>>21)&511u,(va>>12)&511u};unsigned i;for(i=0;i<3;i++){uint64_t p=t[ix[i]]&NUS_X86_64_PTE_ADDRESS_MASK;if(!(t[ix[i]]&1u)||ptr(f,p,&t))return 0;}return &t[ix[3]];}
int main(void){
 nusantara_os_physical_frame_allocator_t pmm={0};nusantara_os_memory_extent_t ex={0x100000,0x4000};uint8_t bitmap[1]={0};
 nus_x86_64_page_table_ops ops={0};nus_x86_64_native_user_stack s={0};fixture f={0};uint64_t frames[4];uint8_t mapped[4];uint64_t base=0x70000000u;uint64_t *a,*b;
 assert(nusantara_os_pmm_init(&pmm,&ex,1,bitmap,sizeof(bitmap))==NUSANTARA_OS_PMM_OK);
 ops.context=&f;ops.table_pointer=ptr;ops.allocate_table=alloc;ops.release_table=release;ops.invalidate_page_sync=inv;
 assert(nus_x86_64_native_user_stack_init(&s,&pmm,&ops,0x1000,48,zero,&f,frames,mapped,4)==0);
 assert(nus_x86_64_native_user_stack_create(&s,base,2)==0);
 assert(s.active&&s.page_count==2&&s.stack_top==base+8192&&f.zeroed==2);
 a=leaf(&f,base);b=leaf(&f,base+4096);assert(a&&b);
 assert((*a&(NUS_X86_64_PTE_PRESENT|NUS_X86_64_PTE_USER|NUS_X86_64_PTE_WRITABLE|NUS_X86_64_PTE_NO_EXECUTE))==(NUS_X86_64_PTE_PRESENT|NUS_X86_64_PTE_USER|NUS_X86_64_PTE_WRITABLE|NUS_X86_64_PTE_NO_EXECUTE));
 assert((*b&NUS_X86_64_PTE_PRESENT)!=0u);
 assert(leaf(&f,base-4096)==0||((*leaf(&f,base-4096)&1u)==0u));
 assert(leaf(&f,base+8192)==0||((*leaf(&f,base+8192)&1u)==0u));
 assert(nus_x86_64_native_user_stack_create(&s,base,2)!=0);
 assert(nus_x86_64_native_user_stack_destroy(&s)==0);
 assert(!s.active&&s.page_count==0&&nusantara_os_pmm_free_frames(&pmm)==4u);
 assert(leaf(&f,base)==0&&leaf(&f,base+4096)==0);
 assert(nus_x86_64_native_user_stack_create(&s,0x0000800000000000u,1)!=0);
 return 0;
}
