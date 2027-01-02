/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-user-entry.h"
#include <assert.h>
#include <stdint.h>
static int write_ok(void *ctx,uint64_t address,uint64_t value) {uint64_t *seen=(uint64_t *)ctx;seen[0]=address;seen[1]=value;return 0;}
static int write_fail(void *ctx,uint64_t address,uint64_t value) {(void)ctx;(void)address;(void)value;return -1;}
static void assert_context_cleared(const nus_x86_64_user_entry_context *c) {
 assert(c->iret.rip==0u&&c->iret.cs==0u&&c->iret.rflags==0u);
 assert(c->iret.rsp==0u&&c->iret.ss==0u);
 assert(c->initial_return_slot==0u&&c->initial_return_value==0u);
 assert(c->ready_for_iret==0u&&c->sysv_process_stack==0u);
}
int main(void) {
 nus_x86_64_native_process_image image={0};
 nus_x86_64_user_entry_context context={0};
 nus_x86_64_process_stack_abi abi={0};
 uint64_t written[2]={0u,UINT64_MAX};
 nus_elf64_pmm_backend backend={0};
 nus_elf64_pmm_page executable={0};
 nus_x86_64_native_user_stack stack={0};
 uint8_t mapped[3]={1u,1u,1u};
 context.iret.rip=UINT64_C(0xdeadbeef);context.ready_for_iret=1u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 assert_context_cleared(&context);
 executable.virtual_page=UINT64_C(0x400000);
 executable.executable=1u;executable.mapped=1u;
 backend.committed=1u;backend.pages=&executable;backend.page_count=1u;
 stack.initialized=1u;stack.active=1u;stack.stack_base=UINT64_C(0x70000000);
 stack.stack_top=UINT64_C(0x70002000);stack.page_count=2u;stack.capacity=3u;stack.mapped=mapped;
 image.initialized=1u;image.loaded=1u;image.elf_backend=&backend;image.user_stack=&stack;
 image.entry_point=UINT64_C(0x400000);image.user_stack_top=stack.stack_top;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==0);
 assert(context.iret.rip==UINT64_C(0x400000));
 assert(context.iret.cs==NUS_X86_64_USER_CODE_SELECTOR);
 assert(context.iret.ss==NUS_X86_64_USER_DATA_SELECTOR);
 assert(context.iret.rflags==UINT64_C(0x202));
 assert(context.iret.rsp==UINT64_C(0x70001ff8));
 assert((context.iret.rsp&15u)==8u);
 assert(context.initial_return_slot==context.iret.rsp);
 assert(context.initial_return_value==0u&&!context.ready_for_iret);
 assert(nus_x86_64_user_entry_seed_return(&context,write_fail,0)==-1);
 assert(!context.ready_for_iret);
 assert(nus_x86_64_user_entry_seed_return(&context,write_ok,written)==0);
 assert(context.ready_for_iret&&written[0]==context.iret.rsp&&written[1]==0u);
 assert(nus_x86_64_user_entry_seed_return(&context,write_ok,written)==-1);
 abi.stack_pointer=UINT64_C(0x70001fd0);abi.stack_top=stack.stack_top;
 abi.argc=0u;abi.argv=abi.stack_pointer+8u;abi.envp=abi.stack_pointer+16u;
 abi.auxv=abi.stack_pointer+24u;abi.ready=1u;
 assert(nus_x86_64_user_entry_prepare_sysv(&image,&abi,&context)==0);
 assert(context.ready_for_iret&&context.sysv_process_stack);
 assert(context.iret.rsp==abi.stack_pointer&&(context.iret.rsp&15u)==0u);
 assert(context.iret.rip==image.entry_point&&context.initial_return_slot==0u);
 assert(nus_x86_64_user_entry_seed_return(&context,write_ok,written)==-1);
 /* The used stack data is in page 1, not page 0. */
 mapped[1]=0u;
 context.iret.rip=UINT64_C(0xdeadbeef);context.ready_for_iret=1u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 assert_context_cleared(&context);
 context.iret.rip=UINT64_C(0xdeadbeef);context.ready_for_iret=1u;
 assert(nus_x86_64_user_entry_prepare_sysv(&image,&abi,&context)==-1);
 assert_context_cleared(&context);
 mapped[1]=1u;
 /* A 48-byte System V payload now straddles page 1 and page 2. */
 stack.stack_top=UINT64_C(0x70002010);stack.page_count=3u;
 image.user_stack_top=stack.stack_top;abi.stack_top=stack.stack_top;
 abi.stack_pointer=UINT64_C(0x70001fe0);
 abi.argv=abi.stack_pointer+8u;abi.envp=abi.stack_pointer+16u;
 abi.auxv=abi.stack_pointer+24u;
 mapped[1]=0u;mapped[2]=1u;
 assert(nus_x86_64_user_entry_prepare_sysv(&image,&abi,&context)==-1);
 /* The legacy 8-byte return slot is only in page 2 and remains valid. */
 assert(nus_x86_64_user_entry_prepare(&image,&context)==0);
 mapped[1]=1u;mapped[2]=0u;
 assert(nus_x86_64_user_entry_prepare_sysv(&image,&abi,&context)==-1);
 mapped[2]=1u;
 assert(nus_x86_64_user_entry_prepare_sysv(&image,&abi,&context)==0);
 abi.stack_pointer+=8u;
 assert(nus_x86_64_user_entry_prepare_sysv(&image,&abi,&context)==-1);
 abi.stack_pointer-=8u;abi.argv+=8u;
 assert(nus_x86_64_user_entry_prepare_sysv(&image,&abi,&context)==-1);
 abi.argv-=8u;
 image.entry_point=UINT64_C(0xffff800000001000);
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 image.entry_point=UINT64_C(0x400000);image.user_stack_top+=8u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 image.user_stack_top=stack.stack_top;executable.executable=0u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 executable.executable=1u;stack.active=0u;
 context.iret.rip=UINT64_C(0xdeadbeef);context.ready_for_iret=1u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 assert_context_cleared(&context);
 stack.active=1u;mapped[2]=0u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 return 0;
}
