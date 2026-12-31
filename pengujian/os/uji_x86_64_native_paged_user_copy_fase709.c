/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-paged-user-copy.h"
typedef struct fixture { uint64_t pages[4][512]; uint64_t physical[4]; uint8_t bytes[4096]; unsigned locks,unlocks,copies; int lock_fail,copy_fail; } fixture;
static int table_pointer(void*p,uint64_t physical,uint64_t**out){fixture*f=p;unsigned i;for(i=0;i<4u;i++)if(f->physical[i]==physical){*out=f->pages[i];return 0;}return -1;}
static int acquire(void*p){fixture*f=p;if(f->lock_fail)return -1;f->locks++;return 0;}
static void release(void*p){((fixture*)p)->unlocks++;}
static int from_user(void*p,void*d,uint64_t a,size_t n){fixture*f=p;f->copies++;if(f->copy_fail||a<0x400000u||n>sizeof(f->bytes)||(a-0x400000u)>sizeof(f->bytes)-n)return -1;memcpy(d,f->bytes+(size_t)(a-0x400000u),n);return 0;}
static int to_user(void*p,uint64_t a,const void*s,size_t n){fixture*f=p;f->copies++;if(f->copy_fail||a<0x400000u||n>sizeof(f->bytes)||(a-0x400000u)>sizeof(f->bytes)-n)return -1;memcpy(f->bytes+(size_t)(a-0x400000u),s,n);return 0;}
int main(void){fixture f={0};nus_x86_64_page_table_ops pt={0};nus_x86_64_paged_user_copy_ops ops;char out[8];const char in[8]={'N','U','S','A','N','T','A','R'};f.physical[0]=0x1000;f.physical[1]=0x2000;f.physical[2]=0x3000;f.physical[3]=0x4000;f.pages[0][0]=0x2007;f.pages[1][1]=0x3007;f.pages[2][0]=0x4007;f.pages[3][0]=0x5007;pt.context=&f;pt.table_pointer=table_pointer;ops.context=&f;ops.page_table=&pt;ops.pml4_physical=0x1000;ops.physical_address_bits=36;ops.acquire_address_space=acquire;ops.release_address_space=release;ops.copy_from_user_fault_safe=from_user;ops.copy_to_user_fault_safe=to_user;memcpy(f.bytes,in,8u);assert(nus_x86_64_copy_from_user_paged(&ops,out,0x400000u,8u)==NUS_X86_64_USER_MEMORY_OK);assert(memcmp(out,in,8u)==0);assert(nus_x86_64_copy_to_user_paged(&ops,0x400010u,in,8u)==NUS_X86_64_USER_MEMORY_OK);assert(memcmp(f.bytes+16u,in,8u)==0);f.pages[2][0]&=~NUS_X86_64_PTE_WRITABLE;assert(nus_x86_64_copy_to_user_paged(&ops,0x400000u,in,8u)==NUS_X86_64_USER_MEMORY_DENIED);f.pages[2][0]|=NUS_X86_64_PTE_WRITABLE;f.copy_fail=1;assert(nus_x86_64_copy_from_user_paged(&ops,out,0x400000u,8u)==NUS_X86_64_USER_MEMORY_FAULT);f.lock_fail=1;assert(nus_x86_64_copy_from_user_paged(&ops,out,0x400000u,8u)==NUS_X86_64_USER_MEMORY_DENIED);assert(f.locks==4u&&f.unlocks==4u&&f.copies==3u);return 0;}
