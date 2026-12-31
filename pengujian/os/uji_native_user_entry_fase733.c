/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-user-entry.h"
#include <assert.h>
#include <stdint.h>
int main(void) {
 nus_x86_64_native_process_image image={0};
 nus_x86_64_user_entry_context context={0};
 nus_elf64_pmm_backend backend={0};
 nus_elf64_pmm_page executable={0};
 nus_x86_64_native_user_stack stack={0};
 uint8_t mapped[2]={1u,1u};
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 executable.virtual_page=UINT64_C(0x400000);
 executable.executable=1u;executable.mapped=1u;
 backend.committed=1u;backend.pages=&executable;backend.page_count=1u;
 stack.initialized=1u;stack.active=1u;stack.stack_base=UINT64_C(0x70000000);
 stack.stack_top=UINT64_C(0x70002000);stack.page_count=2u;stack.mapped=mapped;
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
 image.entry_point=UINT64_C(0xffff800000001000);
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 image.entry_point=UINT64_C(0x400000);image.user_stack_top+=8u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 image.user_stack_top=stack.stack_top;executable.executable=0u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 executable.executable=1u;stack.active=0u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 stack.active=1u;mapped[1]=0u;
 assert(nus_x86_64_user_entry_prepare(&image,&context)==-1);
 return 0;
}
