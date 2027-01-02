/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-paged-user-copy-asm-adapter.h"
typedef struct fixture { unsigned acquire,release; int fail; } fixture;
static int acquire(void *p){fixture*f=p;f->acquire++;return f->fail?-1:0;}
static void release(void *p){((fixture*)p)->release++;}
int main(void){
 fixture f={0};
 nus_x86_64_user_copy_fault_scope scope;
 nus_x86_64_paged_user_copy_asm_adapter adapter;
 nus_x86_64_paged_user_copy_ops ops;
 char byte=0;
 memset(&adapter,0,sizeof(adapter));memset(&ops,0,sizeof(ops));
 nus_x86_64_user_copy_scope_init(&scope);
 assert(nus_x86_64_paged_user_copy_asm_adapter_init(&adapter,&scope,&f,acquire,release)==0);
 ops.context=&adapter;
 ops.acquire_address_space=nus_x86_64_paged_user_copy_asm_acquire;
 ops.release_address_space=nus_x86_64_paged_user_copy_asm_release;
 ops.copy_from_user_fault_safe=nus_x86_64_paged_user_copy_asm_from_user;
 ops.copy_to_user_fault_safe=nus_x86_64_paged_user_copy_asm_to_user;
 assert(ops.acquire_address_space(ops.context)==0);
 ops.release_address_space(ops.context);
 assert(ops.copy_from_user_fault_safe(ops.context,&byte,0x400000u,0u)==0);
 assert(ops.copy_to_user_fault_safe(ops.context,0x400000u,&byte,0u)==0);
 assert(f.acquire==1u&&f.release==1u&&scope.active==0u);
 f.fail=1;
 assert(ops.acquire_address_space(ops.context)!=0);
 assert(f.acquire==2u&&f.release==1u);
 assert(nus_x86_64_paged_user_copy_asm_adapter_init(&adapter,0,&f,acquire,release)!=0);
 return 0;
}
