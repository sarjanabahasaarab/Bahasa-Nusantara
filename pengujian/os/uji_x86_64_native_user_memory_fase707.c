/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-user-memory.h"
typedef struct fixture { uint8_t user[4096]; uint64_t base; unsigned probes,reads,writes; int deny,fail; } fixture;
static int validate(void *p,uint64_t a,size_t n,nus_x86_64_user_memory_access access){fixture*f=p;(void)access;f->probes++;return f->deny||a<f->base||n>sizeof(f->user)||(a-f->base)>sizeof(f->user)-n?-1:0;}
static int from_user(void*p,void*d,uint64_t a,size_t n){fixture*f=p;f->reads++;if(f->fail)return -1;memcpy(d,f->user+(size_t)(a-f->base),n);return 0;}
static int to_user(void*p,uint64_t a,const void*s,size_t n){fixture*f=p;f->writes++;if(f->fail)return -1;memcpy(f->user+(size_t)(a-f->base),s,n);return 0;}
int main(void){fixture f={0};nus_x86_64_user_memory_ops ops={&f,validate,from_user,to_user};nus_x86_64_user_memory m={0};char out[8]={0};const char in[]="nusantara";f.base=UINT64_C(0x400000);memcpy(f.user,"nusantar",8u);assert(nus_x86_64_user_memory_init(&m,&ops)==0);assert(nus_x86_64_copy_from_user(&m,out,f.base,8u)==NUS_X86_64_USER_MEMORY_OK);assert(memcmp(out,"nusantar",8u)==0);assert(nus_x86_64_copy_to_user(&m,f.base+16u,in,8u)==NUS_X86_64_USER_MEMORY_OK);assert(memcmp(f.user+16u,in,8u)==0);f.deny=1;assert(nus_x86_64_copy_from_user(&m,out,f.base,8u)==NUS_X86_64_USER_MEMORY_DENIED);f.deny=0;f.fail=1;assert(nus_x86_64_copy_from_user(&m,out,f.base,8u)==NUS_X86_64_USER_MEMORY_FAULT);assert(nus_x86_64_copy_to_user(&m,f.base,in,8u)==NUS_X86_64_USER_MEMORY_FAULT);assert(nus_x86_64_copy_from_user(&m,out,0u,8u)==NUS_X86_64_USER_MEMORY_RANGE_INVALID);assert(nus_x86_64_copy_from_user(&m,out,UINT64_C(0x00007ffffffffffc),8u)==NUS_X86_64_USER_MEMORY_RANGE_INVALID);assert(nus_x86_64_copy_from_user(&m,out,f.base,NUS_X86_64_USER_COPY_MAX_BYTES+1u)==NUS_X86_64_USER_MEMORY_TOO_LARGE);assert(nus_x86_64_copy_from_user(&m,0,f.base,0u)==NUS_X86_64_USER_MEMORY_OK);assert(f.probes==4u&&f.reads==2u&&f.writes==2u);return 0;}
