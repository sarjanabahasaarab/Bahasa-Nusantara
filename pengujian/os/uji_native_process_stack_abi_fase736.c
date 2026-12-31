/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-process-stack-abi.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef struct fixture { uint64_t base; unsigned char bytes[4096]; int fail; } fixture;
static int write_user(void *opaque,uint64_t address,const void *source,uint64_t length) {
 fixture *f=(fixture *)opaque;
 if(f->fail||address<f->base||length>sizeof(f->bytes)||
    address-f->base>sizeof(f->bytes)-length)return -1;
 memcpy(f->bytes+(size_t)(address-f->base),source,(size_t)length);return 0;
}
int main(void) {
 fixture f={UINT64_C(0x70000000),{0},0};
 nus_x86_64_process_stack_abi out={0};
 uint64_t words[6]={1u,1u,1u,1u,1u,1u};
 const uint64_t top=UINT64_C(0x70001000);
 assert(nus_x86_64_process_stack_abi_build(f.base,top,write_user,&f,&out)==NUS_X86_64_PROCESS_STACK_ABI_OK);
 assert(out.ready==1u&&out.stack_pointer==top-48u&&(out.stack_pointer&15u)==0u);
 assert(out.argc==0u&&out.argv==out.stack_pointer+8u&&out.envp==out.stack_pointer+16u&&out.auxv==out.stack_pointer+24u);
 memcpy(words,f.bytes+(size_t)(out.stack_pointer-f.base),sizeof(words));
 assert(words[0]==0u&&words[1]==0u&&words[2]==0u&&words[3]==NUS_X86_64_SYSV_AT_NULL&&words[4]==0u&&words[5]==0u);
 f.fail=1;memset(&out,0x7f,sizeof(out));
 assert(nus_x86_64_process_stack_abi_build(f.base,top,write_user,&f,&out)==NUS_X86_64_PROCESS_STACK_ABI_WRITE_FAILURE);
 assert(out.ready==0u);
 assert(nus_x86_64_process_stack_abi_build(f.base,top,0,&f,&out)==NUS_X86_64_PROCESS_STACK_ABI_INVALID_ARGUMENT);
 assert(nus_x86_64_process_stack_abi_build(f.base+1u,top,write_user,&f,&out)==NUS_X86_64_PROCESS_STACK_ABI_INVALID_RANGE);
 assert(nus_x86_64_process_stack_abi_build(f.base,top-8u,write_user,&f,&out)==NUS_X86_64_PROCESS_STACK_ABI_INVALID_RANGE);
 assert(nus_x86_64_process_stack_abi_build(f.base,top,write_user,&f,0)==NUS_X86_64_PROCESS_STACK_ABI_INVALID_ARGUMENT);
 return 0;
}
