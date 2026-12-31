/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-user-page-validation.h"
typedef struct fixture { uint64_t pages[8][512]; uint64_t physical[8]; unsigned count; } fixture;
static int table_pointer(void *p,uint64_t physical,uint64_t **out){fixture*f=p;unsigned i;for(i=0;i<f->count;i++)if(f->physical[i]==physical){*out=f->pages[i];return 0;}return -1;}
static void setup(fixture*f){memset(f,0,sizeof(*f));f->count=4;f->physical[0]=0x1000;f->physical[1]=0x2000;f->physical[2]=0x3000;f->physical[3]=0x4000;f->pages[0][0]=0x2000|7u;f->pages[1][1]=0x3000|7u;f->pages[2][0]=0x4000|7u;f->pages[3][0]=0x5000|7u;}
int main(void){fixture f;nus_x86_64_page_table_ops ops={0};setup(&f);ops.context=&f;ops.table_pointer=table_pointer;assert(nus_x86_64_validate_user_range(&ops,0x1000,36u,0x40000000u,1u,0u)==NUS_X86_64_USER_PAGE_OK);assert(nus_x86_64_validate_user_range(&ops,0x1000,36u,0x40000000u,1u,1u)==NUS_X86_64_USER_PAGE_OK);f.pages[1][1]&=~NUS_X86_64_PTE_USER;assert(nus_x86_64_validate_user_range(&ops,0x1000,36u,0x40000000u,1u,0u)==NUS_X86_64_USER_PAGE_SUPERVISOR);f.pages[1][1]|=NUS_X86_64_PTE_USER;f.pages[2][0]&=~NUS_X86_64_PTE_WRITABLE;assert(nus_x86_64_validate_user_range(&ops,0x1000,36u,0x40000000u,1u,1u)==NUS_X86_64_USER_PAGE_READ_ONLY);assert(nus_x86_64_validate_user_range(&ops,0x1000,36u,0x40000fffu,2u,0u)==NUS_X86_64_USER_PAGE_NOT_PRESENT);assert(nus_x86_64_validate_user_range(&ops,0x1000,36u,0x00007fffffffffffu,2u,0u)==NUS_X86_64_USER_PAGE_RANGE_INVALID);assert(nus_x86_64_validate_user_range(&ops,0x1000,36u,0x40000000u,0u,0u)==NUS_X86_64_USER_PAGE_OK);return 0;}
